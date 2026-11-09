/**
 * @file config.h
 * @brief Gestion de la configuration ini de Syncthing Tray
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <windows.h>

#define MAX_URL_LEN 256
#define MAX_API_KEY_LEN 128
#define MAX_PATH_LEN 512

typedef struct {
    char url[MAX_URL_LEN];             /* URL Syncthing (ex: http://127.0.0.1:8384) */
    char host[MAX_URL_LEN];            /* Hote extrait (ex: 127.0.0.1) */
    int port;                          /* Port extrait (ex: 8384) */
    int use_https;                     /* 1 si https://, 0 si http:// */
    char api_key[MAX_API_KEY_LEN];     /* Cle API Syncthing */
    int poll_interval_ms;              /* Intervalle de sondage des debits en ms */
    int event_timeout_sec;             /* Timeout pour le long-polling /rest/events */
    int notify_new_files;              /* 1: Alerte infobulle pour chaque nouveau fichier */
    int notify_errors;                 /* 1: Alerte infobulle en cas de probleme de synchro */
    int notify_sync_start;             /* 1: Alerte quand la synchro commence */
    int balloon_timeout_ms;            /* Duree d'affichage des infobulles */
    int max_recent_files;              /* Nombre de fichiers recents a conserver */
    char config_path[MAX_PATH_LEN];    /* Chemin absolu du fichier config.ini */
} AppConfig;

/* Initialise la configuration et charge les valeurs depuis config.ini */
BOOL config_load(AppConfig* cfg);

/* Sauvegarde d'une valeur dans config.ini si necessaire */
BOOL config_save_string(const AppConfig* cfg, const char* section, const char* key, const char* val);

#endif /* CONFIG_H */
