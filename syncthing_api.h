/**
 * @file syncthing_api.h
 * @brief Client API REST Syncthing en C pur avec WinINet (sans dependance)
 */
#ifndef SYNCTHING_API_H
#define SYNCTHING_API_H

#include <windows.h>
#include <wininet.h>
#include "config.h"

#define MAX_FOLDERS 128
#define MAX_RECENT_ITEMS 30
#define MAX_ITEM_NAME_LEN 260
#define MAX_FOLDER_NAME_LEN 64

/* Etat global de Syncthing */
typedef enum {
    ST_STATE_OFFLINE = 0,
    ST_STATE_IDLE,
    ST_STATE_SYNCING,
    ST_STATE_ERROR,
    ST_STATE_PAUSED
} SyncthingGlobalState;

/* Type d'action sur un fichier synchronise */
typedef enum {
    ST_ACTION_RECEIVE = 0,    /* Reception : telechargement d'un fichier distant */
    ST_ACTION_SEND,           /* Envoi : creation ou modification locale partagee */
    ST_ACTION_DELETE,         /* Suppression : fichier supprime */
    ST_ACTION_RENAME,         /* Renommage : fichier renomme (ancien -> nouveau) */
    ST_ACTION_METADATA,       /* Metadonnees modifiees */
    ST_ACTION_ERROR           /* Erreur sur le fichier */
} SyncthingFileActionType;

/* Detail d'un fichier recent synchronise */
typedef struct {
    char filename[MAX_ITEM_NAME_LEN];
    char old_filename[MAX_ITEM_NAME_LEN]; /* Nom d'origine en cas de renommage */
    char folder[MAX_FOLDER_NAME_LEN];
    char action_label[24];                /* "Reçu", "Envoyé", "Supprimé", "Renommé", "Erreur" */
    SyncthingFileActionType action_type;
    int is_error;                         /* 1 si erreur sur ce fichier, 0 si succes */
    char error_msg[128];
    char time_str[32];                    /* "14:23:05" */
    DWORD timestamp;                      /* GetTickCount() de reception */
} RecentSyncedFile;

/* Information sur un dossier partage */
typedef struct {
    char id[MAX_FOLDER_NAME_LEN];
    char label[MAX_FOLDER_NAME_LEN];
    char state[32];           /* "idle", "syncing", "scanning", "error" */
    double completion_pct;    /* 0.0 a 100.0 */
    int error_count;
} SyncthingFolderInfo;

/* Snapshot complet d'etat Syncthing pour l'UI */
typedef struct {
    SyncthingGlobalState global_state;
    char my_id[64];
    int is_paused;
    long long in_bytes_total;
    long long out_bytes_total;
    double download_rate_bps; /* Vitesse en octets / sec */
    double upload_rate_bps;
    DWORD last_sample_tick;
    int folder_count;
    SyncthingFolderInfo folders[MAX_FOLDERS];
    int recent_count;
    RecentSyncedFile recent_files[MAX_RECENT_ITEMS];
    int last_event_id;
    char last_error[256];
} SyncthingSnapshot;

/* Context API */
typedef struct {
    HINTERNET hInternet;
    HINTERNET hConnect;
    AppConfig config;
    SyncthingSnapshot snapshot;
    CRITICAL_SECTION cs_lock;  /* Protection multi-thread du snapshot */
    int running;
} SyncthingClient;

/* Initialisation et fermeture du client API */
BOOL syncthing_client_init(SyncthingClient* client, const AppConfig* cfg);
void syncthing_client_close(SyncthingClient* client);

/* Operations REST WinINet */
BOOL syncthing_http_get(SyncthingClient* client, const char* path, char* out_buf, size_t buf_size, int timeout_sec);
BOOL syncthing_http_post(SyncthingClient* client, const char* path, const char* post_data);

/* Sondage d'etat systeme et debits */
BOOL syncthing_poll_system_status(SyncthingClient* client);
BOOL syncthing_poll_connections(SyncthingClient* client);
BOOL syncthing_poll_folders(SyncthingClient* client);

/* Ecoute des evenements en direct (Long-Polling) */
/* Renvoie le nombre de nouveaux evenements traites, ou -1 en cas d'echec */
int syncthing_poll_events(SyncthingClient* client, HWND hNotifyWnd, UINT wmFileSynced, UINT wmSyncError, UINT wmSyncState);

/* Controle de Syncthing */
BOOL syncthing_pause(SyncthingClient* client);
BOOL syncthing_resume(SyncthingClient* client);

/* Acces securise au snapshot pour l'interface graphique */
void syncthing_copy_snapshot(SyncthingClient* client, SyncthingSnapshot* out_snap);
void syncthing_add_recent_file(SyncthingClient* client, const char* filename, const char* old_filename, const char* folder, SyncthingFileActionType action_type, int is_error, const char* err_msg);

#endif /* SYNCTHING_API_H */
