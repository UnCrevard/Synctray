/**
 * @file syncthing_api.c
 * @brief Implementation des appels REST Syncthing et du traitement des evenements
 */
#include "syncthing_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BUFFER_SIZE_LARGE (128 * 1024)
#define BUFFER_SIZE_SMALL (16 * 1024)

/* ------------------------------------------------------------------------- */
/* Mini-parser JSON leger sans dependance externe                            */
/* ------------------------------------------------------------------------- */

static const char* skip_whitespace(const char* p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return p;
}

static BOOL json_find_key(const char* json, const char* key, const char** out_val) {
    if (!json || !key) return FALSE;

    char pattern[128];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    size_t pat_len = strlen(pattern);

    const char* p = json;
    while ((p = strstr(p, pattern)) != NULL) {
        p += pat_len;
        p = skip_whitespace(p);
        if (*p == ':') {
            p++;
            *out_val = skip_whitespace(p);
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL json_extract_string(const char* val_start, char* out, size_t max_len) {
    if (!val_start || *val_start != '"') return FALSE;
    val_start++; /* Sauter le premier guillemet */

    size_t i = 0;
    while (*val_start && *val_start != '"' && i + 1 < max_len) {
        if (*val_start == '\\' && *(val_start + 1)) {
            val_start++;
            if (*val_start == 'n') out[i++] = '\n';
            else if (*val_start == 'r') out[i++] = '\r';
            else if (*val_start == 't') out[i++] = '\t';
            else out[i++] = *val_start;
        } else {
            out[i++] = *val_start;
        }
        val_start++;
    }
    out[i] = '\0';
    return TRUE;
}

static BOOL json_extract_int(const char* val_start, int* out) {
    if (!val_start) return FALSE;
    *out = atoi(val_start);
    return TRUE;
}

static BOOL json_extract_int64(const char* val_start, long long* out) {
    if (!val_start) return FALSE;
    *out = _atoi64(val_start);
    return TRUE;
}

/* ------------------------------------------------------------------------- */
/* Client HTTP WinINet                                                       */
/* ------------------------------------------------------------------------- */

BOOL syncthing_client_init(SyncthingClient* client, const AppConfig* cfg) {
    if (!client || !cfg) return FALSE;
    memset(client, 0, sizeof(SyncthingClient));
    memcpy(&client->config, cfg, sizeof(AppConfig));

    InitializeCriticalSection(&client->cs_lock);

    client->snapshot.global_state = ST_STATE_OFFLINE;
    client->snapshot.last_sample_tick = GetTickCount();

    client->hInternet = InternetOpenA(
        "SyncthingTrayWin32/1.0",
        INTERNET_OPEN_TYPE_PRECONFIG,
        NULL, NULL, 0
    );

    if (!client->hInternet) {
        return FALSE;
    }

    client->hConnect = InternetConnectA(
        client->hInternet,
        client->config.host,
        (INTERNET_PORT)client->config.port,
        NULL, NULL,
        INTERNET_SERVICE_HTTP,
        0, 0
    );

    if (!client->hConnect) {
        InternetCloseHandle(client->hInternet);
        client->hInternet = NULL;
        return FALSE;
    }

    client->running = 1;
    return TRUE;
}

void syncthing_client_close(SyncthingClient* client) {
    if (!client) return;
    client->running = 0;

    if (client->hConnect) {
        InternetCloseHandle(client->hConnect);
        client->hConnect = NULL;
    }
    if (client->hInternet) {
        InternetCloseHandle(client->hInternet);
        client->hInternet = NULL;
    }

    DeleteCriticalSection(&client->cs_lock);
}

BOOL syncthing_http_get(SyncthingClient* client, const char* path, char* out_buf, size_t buf_size, int timeout_sec) {
    if (!client || !client->hConnect || !path || !out_buf) return FALSE;

    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_KEEP_CONNECTION;
    if (client->config.use_https) {
        flags |= INTERNET_FLAG_SECURE | INTERNET_FLAG_IGNORE_CERT_CN_INVALID | INTERNET_FLAG_IGNORE_CERT_DATE_INVALID;
    }

    HINTERNET hReq = HttpOpenRequestA(
        client->hConnect,
        "GET",
        path,
        NULL, NULL, NULL,
        flags, 0
    );

    if (!hReq) return FALSE;

    /* Configuration du timeout */
    if (timeout_sec > 0) {
        DWORD ms = timeout_sec * 1000;
        InternetSetOptionA(hReq, INTERNET_OPTION_RECEIVE_TIMEOUT, &ms, sizeof(ms));
    }

    /* Ajout du header X-API-Key */
    char headers[256];
    snprintf(headers, sizeof(headers), "X-API-Key: %s\r\nUser-Agent: SyncthingTray/1.0\r\n", client->config.api_key);
    HttpAddRequestHeadersA(hReq, headers, (DWORD)-1, HTTP_ADDREQ_FLAG_REPLACE | HTTP_ADDREQ_FLAG_ADD);

    BOOL sent = HttpSendRequestA(hReq, NULL, 0, NULL, 0);
    if (!sent) {
        InternetCloseHandle(hReq);
        return FALSE;
    }

    /* Verification du code HTTP */
    DWORD status_code = 0;
    DWORD sc_size = sizeof(status_code);
    HttpQueryInfoA(hReq, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &status_code, &sc_size, NULL);

    if (status_code != 200) {
        InternetCloseHandle(hReq);
        return FALSE;
    }

    /* Lecture de la reponse */
    DWORD bytes_read = 0;
    size_t total_read = 0;
    out_buf[0] = '\0';

    while (total_read + 1 < buf_size) {
        DWORD to_read = (DWORD)(buf_size - 1 - total_read);
        if (!InternetReadFile(hReq, out_buf + total_read, to_read, &bytes_read) || bytes_read == 0) {
            break;
        }
        total_read += bytes_read;
    }

    out_buf[total_read] = '\0';
    InternetCloseHandle(hReq);
    return TRUE;
}

BOOL syncthing_http_post(SyncthingClient* client, const char* path, const char* post_data) {
    if (!client || !client->hConnect || !path) return FALSE;

    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE;
    if (client->config.use_https) {
        flags |= INTERNET_FLAG_SECURE | INTERNET_FLAG_IGNORE_CERT_CN_INVALID | INTERNET_FLAG_IGNORE_CERT_DATE_INVALID;
    }

    HINTERNET hReq = HttpOpenRequestA(client->hConnect, "POST", path, NULL, NULL, NULL, flags, 0);
    if (!hReq) return FALSE;

    char headers[256];
    snprintf(headers, sizeof(headers), "X-API-Key: %s\r\nContent-Type: application/json\r\n", client->config.api_key);
    HttpAddRequestHeadersA(hReq, headers, (DWORD)-1, HTTP_ADDREQ_FLAG_REPLACE | HTTP_ADDREQ_FLAG_ADD);

    DWORD data_len = post_data ? (DWORD)strlen(post_data) : 0;
    BOOL sent = HttpSendRequestA(hReq, NULL, 0, (LPVOID)post_data, data_len);

    InternetCloseHandle(hReq);
    return sent;
}

/* ------------------------------------------------------------------------- */
/* Operations et Sondage API                                                */
/* ------------------------------------------------------------------------- */

BOOL syncthing_poll_system_status(SyncthingClient* client) {
    static char buf[BUFFER_SIZE_SMALL];
    if (!syncthing_http_get(client, "/rest/system/status", buf, sizeof(buf), 5)) {
        EnterCriticalSection(&client->cs_lock);
        client->snapshot.global_state = ST_STATE_OFFLINE;
        LeaveCriticalSection(&client->cs_lock);
        return FALSE;
    }

    const char* val = NULL;
    char my_id[64] = {0};
    if (json_find_key(buf, "myID", &val)) {
        json_extract_string(val, my_id, sizeof(my_id));
    }

    EnterCriticalSection(&client->cs_lock);
    if (my_id[0]) {
        strncpy(client->snapshot.my_id, my_id, sizeof(client->snapshot.my_id) - 1);
    }
    if (client->snapshot.global_state == ST_STATE_OFFLINE) {
        client->snapshot.global_state = ST_STATE_IDLE;
    }
    LeaveCriticalSection(&client->cs_lock);

    return TRUE;
}

BOOL syncthing_poll_connections(SyncthingClient* client) {
    static char buf[BUFFER_SIZE_SMALL];
    if (!syncthing_http_get(client, "/rest/system/connections", buf, sizeof(buf), 5)) {
        return FALSE;
    }

    const char* total_ptr = NULL;
    if (!json_find_key(buf, "total", &total_ptr)) {
        return FALSE;
    }

    const char* in_ptr = NULL;
    const char* out_ptr = NULL;
    long long in_bytes = 0;
    long long out_bytes = 0;

    if (json_find_key(total_ptr, "inBytesTotal", &in_ptr)) {
        json_extract_int64(in_ptr, &in_bytes);
    }
    if (json_find_key(total_ptr, "outBytesTotal", &out_ptr)) {
        json_extract_int64(out_ptr, &out_bytes);
    }

    DWORD now = GetTickCount();

    EnterCriticalSection(&client->cs_lock);
    DWORD dt = now - client->snapshot.last_sample_tick;
    if (dt >= 800 && client->snapshot.last_sample_tick > 0 && client->snapshot.in_bytes_total > 0) {
        double seconds = (double)dt / 1000.0;
        long long delta_in = in_bytes - client->snapshot.in_bytes_total;
        long long delta_out = out_bytes - client->snapshot.out_bytes_total;

        if (delta_in >= 0) client->snapshot.download_rate_bps = (double)delta_in / seconds;
        if (delta_out >= 0) client->snapshot.upload_rate_bps = (double)delta_out / seconds;
    }

    client->snapshot.in_bytes_total = in_bytes;
    client->snapshot.out_bytes_total = out_bytes;
    client->snapshot.last_sample_tick = now;

    /* Si un transfert significatif est en cours, marquer comme synchronisation */
    if (client->snapshot.download_rate_bps > 5000 || client->snapshot.upload_rate_bps > 5000) {
        if (client->snapshot.global_state != ST_STATE_ERROR && !client->snapshot.is_paused) {
            client->snapshot.global_state = ST_STATE_SYNCING;
        }
    }
    LeaveCriticalSection(&client->cs_lock);

    return TRUE;
}

BOOL syncthing_poll_folders(SyncthingClient* client) {
    /* Interroge /rest/config/folders pour recuperer l'integralite des partages */
    static char buf[BUFFER_SIZE_LARGE];
    if (!syncthing_http_get(client, "/rest/config/folders", buf, sizeof(buf), 8)) {
        return FALSE;
    }

    EnterCriticalSection(&client->cs_lock);
    client->snapshot.folder_count = 0;

    /* Le JSON renvoye par Syncthing est un tableau d'objets [ { ... }, { ... } ] */
    const char* p = buf;
    while (*p && *p != '[') p++;
    if (*p == '[') p++;

    while (*p && client->snapshot.folder_count < MAX_FOLDERS) {
        /* Trouver le debut du prochain objet dossier au niveau racine */
        while (*p && *p != '{') p++;
        if (!*p) break;

        const char* obj_start = p;
        int depth = 0;
        const char* obj_end = NULL;

        /* Trouver l'accolade fermante correspondante a cet objet dossier */
        const char* scan = obj_start;
        while (*scan) {
            if (*scan == '{') {
                depth++;
            } else if (*scan == '}') {
                depth--;
                if (depth == 0) {
                    obj_end = scan;
                    break;
                }
            } else if (*scan == '"') {
                /* Ignorer les accolades qui se trouveraient a l'interieur d'une chaine */
                scan++;
                while (*scan && *scan != '"') {
                    if (*scan == '\\' && *(scan + 1)) scan++;
                    scan++;
                }
                if (!*scan) break;
            }
            scan++;
        }

        if (!obj_end) break;

        /* Extraire l'objet du dossier */
        size_t obj_len = (size_t)(obj_end - obj_start + 1);
        char obj_buf[4096];
        if (obj_len >= sizeof(obj_buf)) obj_len = sizeof(obj_buf) - 1;
        memcpy(obj_buf, obj_start, obj_len);
        obj_buf[obj_len] = '\0';

        char fid[MAX_FOLDER_NAME_LEN] = {0};
        char flabel[MAX_FOLDER_NAME_LEN] = {0};
        const char* val = NULL;

        if (json_find_key(obj_buf, "id", &val)) {
            json_extract_string(val, fid, sizeof(fid));
        }
        if (json_find_key(obj_buf, "label", &val)) {
            json_extract_string(val, flabel, sizeof(flabel));
        }

        /* Si le label est vide, utiliser l'ID du dossier */
        if (!flabel[0] && fid[0]) {
            strncpy(flabel, fid, sizeof(flabel) - 1);
        }

        if (fid[0]) {
            int idx = client->snapshot.folder_count++;
            strncpy(client->snapshot.folders[idx].id, fid, MAX_FOLDER_NAME_LEN - 1);
            strncpy(client->snapshot.folders[idx].label, flabel, MAX_FOLDER_NAME_LEN - 1);
            strcpy(client->snapshot.folders[idx].state, "idle");
            client->snapshot.folders[idx].completion_pct = 100.0;
        }

        p = obj_end + 1;
    }
    LeaveCriticalSection(&client->cs_lock);

    return TRUE;
}

void syncthing_add_recent_file(SyncthingClient* client, const char* filename, const char* old_filename, const char* folder, SyncthingFileActionType action_type, int is_error, const char* err_msg) {
    if (!client || !filename || !filename[0]) return;
    EnterCriticalSection(&client->cs_lock);

    DWORD now = GetTickCount();

    /* 1. Detection intelligente d'un renommage :
     * Si l'element le plus recent etait une suppression dans le meme dossier (en moins de 3.5s)
     * et qu'une creation/reception/envoi survient, alors il s'agit d'un RENOMMAGE (suppression + creation).
     */
    if (client->snapshot.recent_count > 0 &&
        (action_type == ST_ACTION_RECEIVE || action_type == ST_ACTION_SEND) &&
        client->snapshot.recent_files[0].action_type == ST_ACTION_DELETE &&
        strcmp(client->snapshot.recent_files[0].folder, folder ? folder : "default") == 0 &&
        (now - client->snapshot.recent_files[0].timestamp) < 3500) {

        RecentSyncedFile* item = &client->snapshot.recent_files[0];
        strncpy(item->old_filename, item->filename, sizeof(item->old_filename) - 1);
        strncpy(item->filename, filename, sizeof(item->filename) - 1);
        item->action_type = ST_ACTION_RENAME;
        strcpy(item->action_label, "Renommé");
        item->timestamp = now;
        LeaveCriticalSection(&client->cs_lock);
        return;
    }

    /* 2. Anti-doublon pour le meme fichier dans le meme dossier en moins de 2 secondes */
    if (client->snapshot.recent_count > 0 &&
        strcmp(client->snapshot.recent_files[0].filename, filename) == 0 &&
        strcmp(client->snapshot.recent_files[0].folder, folder ? folder : "default") == 0 &&
        (now - client->snapshot.recent_files[0].timestamp) < 2000) {

        RecentSyncedFile* item = &client->snapshot.recent_files[0];
        item->action_type = action_type;
        item->is_error = is_error;
        if (err_msg && err_msg[0]) strncpy(item->error_msg, err_msg, sizeof(item->error_msg) - 1);
        if (action_type == ST_ACTION_DELETE) strcpy(item->action_label, "Supprimé");
        else if (action_type == ST_ACTION_SEND) strcpy(item->action_label, "Envoyé");
        else if (action_type == ST_ACTION_RENAME) strcpy(item->action_label, "Renommé");
        else if (action_type == ST_ACTION_ERROR || is_error) strcpy(item->action_label, "Erreur");
        else strcpy(item->action_label, "Reçu");
        LeaveCriticalSection(&client->cs_lock);
        return;
    }

    /* 3. Decaler les anciens elements */
    int max_keep = client->config.max_recent_files;
    if (max_keep > MAX_RECENT_ITEMS) max_keep = MAX_RECENT_ITEMS;

    for (int i = max_keep - 1; i > 0; i--) {
        client->snapshot.recent_files[i] = client->snapshot.recent_files[i - 1];
    }

    /* Inserer en tete */
    RecentSyncedFile* item = &client->snapshot.recent_files[0];
    memset(item, 0, sizeof(RecentSyncedFile));

    strncpy(item->filename, filename, MAX_ITEM_NAME_LEN - 1);
    if (old_filename && old_filename[0]) {
        strncpy(item->old_filename, old_filename, MAX_ITEM_NAME_LEN - 1);
    }
    strncpy(item->folder, folder ? folder : "default", MAX_FOLDER_NAME_LEN - 1);

    item->action_type = action_type;
    item->is_error = is_error;

    if (action_type == ST_ACTION_DELETE) {
        strcpy(item->action_label, "Supprimé");
    } else if (action_type == ST_ACTION_SEND) {
        strcpy(item->action_label, "Envoyé");
    } else if (action_type == ST_ACTION_RENAME) {
        strcpy(item->action_label, "Renommé");
    } else if (action_type == ST_ACTION_ERROR || is_error) {
        strcpy(item->action_label, "Erreur");
        item->action_type = ST_ACTION_ERROR;
    } else if (action_type == ST_ACTION_METADATA) {
        strcpy(item->action_label, "Métadonnées");
    } else {
        strcpy(item->action_label, "Reçu");
    }

    if (err_msg) {
        strncpy(item->error_msg, err_msg, sizeof(item->error_msg) - 1);
    }

    time_t rawtime;
    struct tm* timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    if (timeinfo) {
        strftime(item->time_str, sizeof(item->time_str), "%H:%M:%S", timeinfo);
    } else {
        strcpy(item->time_str, "maintenant");
    }

    item->timestamp = now;

    if (client->snapshot.recent_count < max_keep) {
        client->snapshot.recent_count++;
    }

    LeaveCriticalSection(&client->cs_lock);
}

int syncthing_poll_events(SyncthingClient* client, HWND hNotifyWnd, UINT wmFileSynced, UINT wmSyncError, UINT wmSyncState) {
    static char buf[BUFFER_SIZE_LARGE];
    char path[256];

    int since = client->snapshot.last_event_id;
    /* On demande explicitement LocalChangeDetected et RemoteChangeDetected en plus des evenements standards */
    snprintf(path, sizeof(path),
             "/rest/events?events=ItemFinished,LocalChangeDetected,RemoteChangeDetected,ItemStarted,StateChanged,FolderCompletion&since=%d&limit=30&timeout=%d",
             since, client->config.event_timeout_sec);

    if (!syncthing_http_get(client, path, buf, sizeof(buf), client->config.event_timeout_sec + 5)) {
        return -1;
    }

    /* Parcours du tableau d'evenements */
    const char* p = buf;
    int events_count = 0;
    int max_id_seen = since;

    while ((p = strstr(p, "\"type\":")) != NULL) {
        const char* type_start = p + 7;
        type_start = skip_whitespace(type_start);

        char ev_type[64] = {0};
        json_extract_string(type_start, ev_type, sizeof(ev_type));

        /* Extraire l'ID */
        const char* id_ptr = NULL;
        int ev_id = 0;
        const char* obj_start = p;
        while (obj_start > buf && *obj_start != '{') obj_start--;

        if (json_find_key(obj_start, "id", &id_ptr)) {
            json_extract_int(id_ptr, &ev_id);
            if (ev_id > max_id_seen) max_id_seen = ev_id;
        }

        /* Trouver le bloc "data" */
        const char* data_ptr = NULL;
        json_find_key(p, "data", &data_ptr);

        if (strcmp(ev_type, "LocalChangeDetected") == 0 && data_ptr) {
            char item_name[MAX_ITEM_NAME_LEN] = {0};
            char folder_name[MAX_FOLDER_NAME_LEN] = {0};
            char action_str[32] = {0};
            const char* val = NULL;

            if (json_find_key(data_ptr, "path", &val)) json_extract_string(val, item_name, sizeof(item_name));
            else if (json_find_key(data_ptr, "item", &val)) json_extract_string(val, item_name, sizeof(item_name));

            if (json_find_key(data_ptr, "label", &val)) json_extract_string(val, folder_name, sizeof(folder_name));
            else if (json_find_key(data_ptr, "folder", &val)) json_extract_string(val, folder_name, sizeof(folder_name));

            if (json_find_key(data_ptr, "action", &val)) json_extract_string(val, action_str, sizeof(action_str));

            if (item_name[0]) {
                SyncthingFileActionType actType = ST_ACTION_SEND;
                if (strcmp(action_str, "deleted") == 0 || strcmp(action_str, "delete") == 0) {
                    actType = ST_ACTION_DELETE;
                }
                syncthing_add_recent_file(client, item_name, NULL, folder_name, actType, 0, NULL);
                if (hNotifyWnd) {
                    SyncthingFileActionType finalType = actType;
                    EnterCriticalSection(&client->cs_lock);
                    if (client->snapshot.recent_count > 0) {
                        finalType = client->snapshot.recent_files[0].action_type;
                    }
                    LeaveCriticalSection(&client->cs_lock);
                    PostMessageA(hNotifyWnd, wmFileSynced, (WPARAM)finalType, 0);
                }
            }
        } else if (strcmp(ev_type, "RemoteChangeDetected") == 0 && data_ptr) {
            char item_name[MAX_ITEM_NAME_LEN] = {0};
            char folder_name[MAX_FOLDER_NAME_LEN] = {0};
            char action_str[32] = {0};
            const char* val = NULL;

            if (json_find_key(data_ptr, "path", &val)) json_extract_string(val, item_name, sizeof(item_name));
            else if (json_find_key(data_ptr, "item", &val)) json_extract_string(val, item_name, sizeof(item_name));

            if (json_find_key(data_ptr, "label", &val)) json_extract_string(val, folder_name, sizeof(folder_name));
            else if (json_find_key(data_ptr, "folder", &val)) json_extract_string(val, folder_name, sizeof(folder_name));

            if (json_find_key(data_ptr, "action", &val)) json_extract_string(val, action_str, sizeof(action_str));

            if (item_name[0]) {
                SyncthingFileActionType actType = ST_ACTION_RECEIVE;
                if (strcmp(action_str, "deleted") == 0 || strcmp(action_str, "delete") == 0) {
                    actType = ST_ACTION_DELETE;
                }
                syncthing_add_recent_file(client, item_name, NULL, folder_name, actType, 0, NULL);
                if (hNotifyWnd) {
                    SyncthingFileActionType finalType = actType;
                    EnterCriticalSection(&client->cs_lock);
                    if (client->snapshot.recent_count > 0) {
                        finalType = client->snapshot.recent_files[0].action_type;
                    }
                    LeaveCriticalSection(&client->cs_lock);
                    PostMessageA(hNotifyWnd, wmFileSynced, (WPARAM)finalType, 0);
                }
            }
        } else if (strcmp(ev_type, "ItemFinished") == 0 && data_ptr) {
            char item_name[MAX_ITEM_NAME_LEN] = {0};
            char folder_name[MAX_FOLDER_NAME_LEN] = {0};
            char action[32] = {0};
            char err_buf[128] = {0};
            int has_error = 0;

            const char* val = NULL;
            if (json_find_key(data_ptr, "item", &val)) json_extract_string(val, item_name, sizeof(item_name));
            if (json_find_key(data_ptr, "folder", &val)) json_extract_string(val, folder_name, sizeof(folder_name));
            if (json_find_key(data_ptr, "action", &val)) json_extract_string(val, action, sizeof(action));
            if (json_find_key(data_ptr, "error", &val) && *val != 'n') {
                json_extract_string(val, err_buf, sizeof(err_buf));
                has_error = (err_buf[0] != '\0');
            }

            if (item_name[0]) {
                SyncthingFileActionType actType = ST_ACTION_RECEIVE;
                if (has_error) {
                    actType = ST_ACTION_ERROR;
                } else if (strcmp(action, "delete") == 0 || strcmp(action, "deleted") == 0) {
                    actType = ST_ACTION_DELETE;
                } else if (strcmp(action, "metadata") == 0) {
                    actType = ST_ACTION_METADATA;
                } else {
                    /* Si le debit d'upload est significatif, c'est un envoi */
                    if (client->snapshot.upload_rate_bps > client->snapshot.download_rate_bps &&
                        client->snapshot.upload_rate_bps > 1000) {
                        actType = ST_ACTION_SEND;
                    } else {
                        actType = ST_ACTION_RECEIVE;
                    }
                }

                syncthing_add_recent_file(client, item_name, NULL, folder_name, actType, has_error, err_buf);

                if (hNotifyWnd) {
                    if (has_error) {
                        PostMessageA(hNotifyWnd, wmSyncError, 0, (LPARAM)0);
                    } else {
                        SyncthingFileActionType finalType = actType;
                        EnterCriticalSection(&client->cs_lock);
                        if (client->snapshot.recent_count > 0) {
                            finalType = client->snapshot.recent_files[0].action_type;
                        }
                        LeaveCriticalSection(&client->cs_lock);
                        PostMessageA(hNotifyWnd, wmFileSynced, (WPARAM)finalType, (LPARAM)0);
                    }
                }
            }
        } else if (strcmp(ev_type, "ItemStarted") == 0 && data_ptr) {
            EnterCriticalSection(&client->cs_lock);
            client->snapshot.global_state = ST_STATE_SYNCING;
            LeaveCriticalSection(&client->cs_lock);
            if (hNotifyWnd) PostMessageA(hNotifyWnd, wmSyncState, (WPARAM)ST_STATE_SYNCING, 0);
        } else if (strcmp(ev_type, "StateChanged") == 0 && data_ptr) {
            const char* to_val = NULL;
            char state_str[32] = {0};
            if (json_find_key(data_ptr, "to", &to_val)) {
                json_extract_string(to_val, state_str, sizeof(state_str));
                EnterCriticalSection(&client->cs_lock);
                if (strcmp(state_str, "syncing") == 0) client->snapshot.global_state = ST_STATE_SYNCING;
                else if (strcmp(state_str, "error") == 0) client->snapshot.global_state = ST_STATE_ERROR;
                else if (strcmp(state_str, "idle") == 0) client->snapshot.global_state = ST_STATE_IDLE;
                LeaveCriticalSection(&client->cs_lock);
                if (hNotifyWnd) PostMessageA(hNotifyWnd, wmSyncState, (WPARAM)client->snapshot.global_state, 0);
            }
        }

        events_count++;
        p += 7;
    }

    client->snapshot.last_event_id = max_id_seen;
    return events_count;
}

BOOL syncthing_pause(SyncthingClient* client) {
    BOOL ok = syncthing_http_post(client, "/rest/system/pause", NULL);
    if (ok) {
        EnterCriticalSection(&client->cs_lock);
        client->snapshot.is_paused = 1;
        client->snapshot.global_state = ST_STATE_PAUSED;
        LeaveCriticalSection(&client->cs_lock);
    }
    return ok;
}

BOOL syncthing_resume(SyncthingClient* client) {
    BOOL ok = syncthing_http_post(client, "/rest/system/resume", NULL);
    if (ok) {
        EnterCriticalSection(&client->cs_lock);
        client->snapshot.is_paused = 0;
        client->snapshot.global_state = ST_STATE_IDLE;
        LeaveCriticalSection(&client->cs_lock);
    }
    return ok;
}

void syncthing_copy_snapshot(SyncthingClient* client, SyncthingSnapshot* out_snap) {
    if (!client || !out_snap) return;
    EnterCriticalSection(&client->cs_lock);
    memcpy(out_snap, &client->snapshot, sizeof(SyncthingSnapshot));
    LeaveCriticalSection(&client->cs_lock);
}
