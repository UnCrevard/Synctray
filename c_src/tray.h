/**
 * @file tray.h
 * @brief Gestion de l'icone dans la barre de notification systeme (System Tray)
 */
#ifndef TRAY_H
#define TRAY_H

#include <windows.h>
#include <shellapi.h>
#include "syncthing_api.h"

#define WM_TRAYICON (WM_USER + 100)
#define ID_TRAY_ICON 1001

/* Identifiants des commandes du menu contextuel */
#define IDM_OPEN_WEBUI      2001
#define IDM_TOGGLE_PAUSE    2002
#define IDM_RELOAD_CONFIG   2003
#define IDM_ABOUT           2004
#define IDM_EXIT            2005

/* Gestionnaire du Tray */
typedef struct {
    HWND hWnd;
    HINSTANCE hInstance;
    NOTIFYICONDATAA nid;
    HICON hIconIdle;
    HICON hIconSyncing;
    HICON hIconError;
    HICON hIconPaused;
    SyncthingGlobalState currentState;
    int isVisible;
} TrayManager;

/* Initialisation et suppression du Tray */
BOOL tray_init(TrayManager* tray, HWND hWnd, HINSTANCE hInst);
void tray_cleanup(TrayManager* tray);

/* Mise a jour de l'etat de l'icone et du tooltip */
void tray_update_state(TrayManager* tray, SyncthingGlobalState state, double down_rate, double up_rate);

/* Affichage d'une infobulle Windows native (balloon notification) */
void tray_show_balloon(TrayManager* tray, const char* title, const char* message, DWORD info_flags, UINT timeout_ms);

/* Affichage du menu contextuel lors du clic droit */
void tray_show_context_menu(TrayManager* tray, int is_paused);

#endif /* TRAY_H */
