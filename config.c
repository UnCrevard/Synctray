/**
 * @file config.c
 * @brief Implementation du chargement du fichier config.ini
 */
#include "config.h"
#include <stdio.h>
#include <string.h>

static void parse_url(const char* full_url, char* host, int* port, int* use_https) {
    *use_https = 0;
    *port = 8384;
    host[0] = '\0';

    const char* p = full_url;
    if (strncmp(p, "https://", 8) == 0) {
        *use_https = 1;
        p += 8;
        *port = 443;
    } else if (strncmp(p, "http://", 7) == 0) {
        *use_https = 0;
        p += 7;
        *port = 80;
    }

    /* Trouver le port ou la fin */
    const char* colon = strchr(p, ':');
    const char* slash = strchr(p, '/');

    if (colon && (!slash || colon < slash)) {
        size_t host_len = colon - p;
        if (host_len >= MAX_URL_LEN) host_len = MAX_URL_LEN - 1;
        strncpy(host, p, host_len);
        host[host_len] = '\0';
        *port = atoi(colon + 1);
    } else if (slash) {
        size_t host_len = slash - p;
        if (host_len >= MAX_URL_LEN) host_len = MAX_URL_LEN - 1;
        strncpy(host, p, host_len);
        host[host_len] = '\0';
    } else {
        strncpy(host, p, MAX_URL_LEN - 1);
        host[MAX_URL_LEN - 1] = '\0';
    }

    if (*port <= 0) {
        *port = (*use_https) ? 443 : 8384;
    }
}

static void create_default_config(const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) return;

    fprintf(f, "; ===================================================================\n");
    fprintf(f, "; Configuration de Syncthing Tray (Win32 MinGW64)\n");
    fprintf(f, "; Placez ce fichier dans le meme repertoire que l'executable.\n");
    fprintf(f, "; ===================================================================\n\n");
    fprintf(f, "[syncthing]\n");
    fprintf(f, "; URL de l'instance locale ou distante de Syncthing\n");
    fprintf(f, "url=http://127.0.0.1:8384\n\n");
    fprintf(f, "; Cle API de Syncthing (trouvable dans Actions -> Parametres -> Cle API)\n");
    fprintf(f, "api_key=VOTRE_CLE_API_ICI\n\n");
    fprintf(f, "; Intervalle de verification des debits et statut (en millisecondes)\n");
    fprintf(f, "poll_interval_ms=3000\n\n");
    fprintf(f, "; Timeout de la connexion d'evenements temps reel (en secondes)\n");
    fprintf(f, "event_timeout_sec=30\n\n");
    fprintf(f, "[notifications]\n");
    fprintf(f, "; Activer les bulles de notification lors de l'arrivee d'un nouveau fichier\n");
    fprintf(f, "notify_new_files=1\n\n");
    fprintf(f, "; Activer les alertes en cas de probleme ou d'erreur de synchronisation\n");
    fprintf(f, "notify_errors=1\n\n");
    fprintf(f, "; Notification lors du debut d'une synchronisation\n");
    fprintf(f, "notify_sync_start=0\n\n");
    fprintf(f, "; Duree d'affichage des infobulles Windows en millisecondes\n");
    fprintf(f, "balloon_timeout_ms=3500\n\n");
    fprintf(f, "[ui]\n");
    fprintf(f, "; Nombre maximum de fichiers recents affiches dans le panneau\n");
    fprintf(f, "max_recent_files=10\n");

    fclose(f);
}

BOOL config_load(AppConfig* cfg) {
    if (!cfg) return FALSE;

    /* Obtenir le chemin de l'executable */
    char exe_path[MAX_PATH_LEN] = {0};
    DWORD len = GetModuleFileNameA(NULL, exe_path, MAX_PATH_LEN);
    if (len == 0 || len >= MAX_PATH_LEN) {
        strcpy(exe_path, ".");
    }

    /* Trouver le dernier antislash */
    char* last_slash = strrchr(exe_path, '\\');
    if (last_slash) {
        *(last_slash + 1) = '\0';
    } else {
        strcpy(exe_path, ".\\");
    }

    snprintf(cfg->config_path, MAX_PATH_LEN, "%ssynctray.ini", exe_path);

    /* Verifier si le fichier existe, sinon creer le template par defaut */
    DWORD attrib = GetFileAttributesA(cfg->config_path);
    if (attrib == INVALID_FILE_ATTRIBUTES) {
        create_default_config(cfg->config_path);
    }

    /* Lecture des parametres avec valeurs par defaut robustes */
    GetPrivateProfileStringA("syncthing", "url", "http://127.0.0.1:8384",
                            cfg->url, MAX_URL_LEN, cfg->config_path);

    GetPrivateProfileStringA("syncthing", "api_key", "",
                            cfg->api_key, MAX_API_KEY_LEN, cfg->config_path);

    cfg->poll_interval_ms = GetPrivateProfileIntA("syncthing", "poll_interval_ms", 3000, cfg->config_path);
    if (cfg->poll_interval_ms < 500) cfg->poll_interval_ms = 500;

    cfg->event_timeout_sec = GetPrivateProfileIntA("syncthing", "event_timeout_sec", 30, cfg->config_path);
    if (cfg->event_timeout_sec < 5) cfg->event_timeout_sec = 5;

    cfg->notify_new_files = GetPrivateProfileIntA("notifications", "notify_new_files", 1, cfg->config_path);
    cfg->notify_errors = GetPrivateProfileIntA("notifications", "notify_errors", 1, cfg->config_path);
    cfg->notify_sync_start = GetPrivateProfileIntA("notifications", "notify_sync_start", 0, cfg->config_path);
    cfg->balloon_timeout_ms = GetPrivateProfileIntA("notifications", "balloon_timeout_ms", 3500, cfg->config_path);

    cfg->max_recent_files = GetPrivateProfileIntA("ui", "max_recent_files", 10, cfg->config_path);
    if (cfg->max_recent_files < 1) cfg->max_recent_files = 1;
    if (cfg->max_recent_files > 30) cfg->max_recent_files = 30;

    /* Extraire host, port et https */
    parse_url(cfg->url, cfg->host, &cfg->port, &cfg->use_https);

    return TRUE;
}

BOOL config_save_string(const AppConfig* cfg, const char* section, const char* key, const char* val) {
    if (!cfg || !cfg->config_path[0]) return FALSE;
    return WritePrivateProfileStringA(section, key, val, cfg->config_path);
}
