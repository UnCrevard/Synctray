/**
 * @file main.c
 * @brief Point d'entree WinMain de Syncthing Tray pour Windows MinGW64
 *
 * Compilation :
 *   gcc -mwindows -O2 -s -o SyncTray.exe main.c config.c syncthing_api.c tray.c ui_flyout.c ui_bubble.c resource.o -lwininet -lcomctl32 -lgdi32 -luser32 -lshell32
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <stdio.h>

#include "config.h"
#include "syncthing_api.h"
#include "tray.h"
#include "ui_flyout.h"
#include "ui_bubble.h"

#define MAIN_WND_CLASS "SyncthingTrayHiddenHostClass"

#define WM_APP_FILE_SYNCED (WM_APP + 1)
#define WM_APP_SYNC_ERROR  (WM_APP + 2)
#define WM_APP_SYNC_STATE  (WM_APP + 3)
#define WM_APP_TICK        (WM_APP + 4)

static AppConfig       g_config;
static SyncthingClient g_client;
static TrayManager     g_tray;
static FlyoutWindow    g_flyout;
static InfoBubble      g_bubble;
static HANDLE          g_hWorkerThread = NULL;
static volatile BOOL   g_bWorkerRunning = TRUE;

/* ------------------------------------------------------------------------- */
/* Thread d'arriere-plan : surveillance permanente de Syncthing               */
/* ------------------------------------------------------------------------- */
static DWORD WINAPI syncthing_worker_thread(LPVOID lpParam) {
    HWND hWnd = (HWND)lpParam;

    /* Premier sondage initial */
    syncthing_poll_system_status(&g_client);
    syncthing_poll_folders(&g_client);
    syncthing_poll_connections(&g_client);

    while (g_bWorkerRunning) {
        /* 1. Ecoute du flux d'evenements temps reel /rest/events (long-polling) */
        int ev_res = syncthing_poll_events(&g_client, hWnd,
                                          WM_APP_FILE_SYNCED,
                                          WM_APP_SYNC_ERROR,
                                          WM_APP_SYNC_STATE);

        /* Si echec reseau, temporisation avant reprise */
        if (ev_res < 0) {
            PostMessageA(hWnd, WM_APP_SYNC_STATE, (WPARAM)ST_STATE_OFFLINE, 0);
            Sleep(3000);
            syncthing_poll_system_status(&g_client);
            continue;
        }

        /* 2. Sondage regulier des debits et de la connectivite */
        syncthing_poll_connections(&g_client);
        syncthing_poll_system_status(&g_client);

        /* Notification du thread UI pour rafraichir le panneau et le tooltip */
        PostMessageA(hWnd, WM_APP_TICK, 0, 0);

        /* Courte pause pour laisser respirer le processeur si aucun event */
        Sleep(500);
    }

    return 0;
}

/* ------------------------------------------------------------------------- */
/* Procedure de fenetre principale hote                                       */
/* ------------------------------------------------------------------------- */
static LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            /* Initialisation du Tray avec icones haute definition (32-bit ARGB) */
            if (!tray_init(&g_tray, hWnd, GetModuleHandle(NULL))) {
                MessageBoxA(NULL, "Impossible d'initialiser l'icone dans la barre des taches.", "Erreur", MB_ICONERROR);
                return -1;
            }

            /* Initialisation du panneau volant */
            ui_flyout_init(&g_flyout, GetModuleHandle(NULL), &g_client);

            /* Initialisation de la bulle d'information flottante autonome (sans Action Center) */
            ui_bubble_init(&g_bubble, GetModuleHandle(NULL));

            /* Lancement du thread d'arriere-plan */
            g_bWorkerRunning = TRUE;
            g_hWorkerThread = CreateThread(NULL, 0, syncthing_worker_thread, (LPVOID)hWnd, 0, NULL);
            return 0;
        }

        case WM_TRAYICON: {
            switch (lParam) {
                case WM_LBUTTONUP:
                    /* CLIC SIMPLE : fermer la bulle si active et basculer le panneau volant */
                    ui_bubble_hide(&g_bubble);
                    ui_flyout_toggle(&g_flyout);
                    break;

                case WM_RBUTTONUP: {
                    /* CLIC DROIT : afficher le menu contextuel natif */
                    SyncthingSnapshot snap;
                    syncthing_copy_snapshot(&g_client, &snap);
                    tray_show_context_menu(&g_tray, snap.is_paused);
                    break;
                }
            }
            return 0;
        }

        case WM_APP_FILE_SYNCED: {
            /* Un changement de fichier est survenu : afficher une bulle discrete contextualisee */
            if (g_config.notify_new_files) {
                SyncthingSnapshot snap;
                syncthing_copy_snapshot(&g_client, &snap);
                if (snap.recent_count > 0) {
                    RecentSyncedFile* latest = &snap.recent_files[0];
                    char bubbleTitle[128] = {0};
                    char bubbleMsg[320] = {0};
                    BubbleType bType = BUBBLE_TYPE_RECEIVE;

                    switch (latest->action_type) {
                        case ST_ACTION_DELETE:
                            snprintf(bubbleTitle, sizeof(bubbleTitle), "Syncthing • Fichier supprimé");
                            snprintf(bubbleMsg, sizeof(bubbleMsg), "Dossier : %s\n%s", latest->folder, latest->filename);
                            bType = BUBBLE_TYPE_DELETE;
                            break;

                        case ST_ACTION_RENAME:
                            snprintf(bubbleTitle, sizeof(bubbleTitle), "Syncthing • Fichier renommé");
                            if (latest->old_filename[0]) {
                                snprintf(bubbleMsg, sizeof(bubbleMsg), "Dossier : %s\n%s → %s",
                                         latest->folder, latest->old_filename, latest->filename);
                            } else {
                                snprintf(bubbleMsg, sizeof(bubbleMsg), "Dossier : %s\n%s", latest->folder, latest->filename);
                            }
                            bType = BUBBLE_TYPE_RENAME;
                            break;

                        case ST_ACTION_SEND:
                            snprintf(bubbleTitle, sizeof(bubbleTitle), "Syncthing • Fichier envoyé");
                            snprintf(bubbleMsg, sizeof(bubbleMsg), "Dossier : %s\n%s", latest->folder, latest->filename);
                            bType = BUBBLE_TYPE_SEND;
                            break;

                        case ST_ACTION_RECEIVE:
                        default:
                            snprintf(bubbleTitle, sizeof(bubbleTitle), "Syncthing • Fichier reçu");
                            snprintf(bubbleMsg, sizeof(bubbleMsg), "Dossier : %s\n%s", latest->folder, latest->filename);
                            bType = BUBBLE_TYPE_RECEIVE;
                            break;
                    }

                    /* Bulle flottante discrete Unicode sans pollution du Centre de notifications */
                    ui_bubble_show(&g_bubble, bubbleTitle, bubbleMsg, bType, g_config.balloon_timeout_ms);
                }
            }
            ui_flyout_refresh(&g_flyout);
            return 0;
        }

        case WM_APP_SYNC_ERROR: {
            /* Erreur survenue pendant la synchronisation : bulle discrete d'alerte rouge */
            if (g_config.notify_errors) {
                SyncthingSnapshot snap;
                syncthing_copy_snapshot(&g_client, &snap);
                const char* errMsg = (snap.recent_count > 0 && snap.recent_files[0].is_error && snap.recent_files[0].error_msg[0])
                                     ? snap.recent_files[0].error_msg : "Erreur rencontrée lors du transfert.";
                char bubbleMsg[320];
                if (snap.recent_count > 0 && snap.recent_files[0].filename[0]) {
                    snprintf(bubbleMsg, sizeof(bubbleMsg), "Fichier : %s\n%s", snap.recent_files[0].filename, errMsg);
                } else {
                    snprintf(bubbleMsg, sizeof(bubbleMsg), "%s", errMsg);
                }
                ui_bubble_show(&g_bubble, "Syncthing • Alerte synchronisation", bubbleMsg, BUBBLE_TYPE_ERROR, g_config.balloon_timeout_ms);
            }
            tray_update_state(&g_tray, ST_STATE_ERROR, 0, 0);
            ui_flyout_refresh(&g_flyout);
            return 0;
        }

        case WM_APP_SYNC_STATE: {
            SyncthingGlobalState state = (SyncthingGlobalState)wParam;
            SyncthingSnapshot snap;
            syncthing_copy_snapshot(&g_client, &snap);
            tray_update_state(&g_tray, state, snap.download_rate_bps, snap.upload_rate_bps);
            ui_flyout_refresh(&g_flyout);
            return 0;
        }

        case WM_APP_TICK: {
            SyncthingSnapshot snap;
            syncthing_copy_snapshot(&g_client, &snap);
            tray_update_state(&g_tray, snap.global_state, snap.download_rate_bps, snap.upload_rate_bps);
            ui_flyout_refresh(&g_flyout);
            return 0;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            switch (wmId) {
                case IDM_OPEN_WEBUI:
                    ShellExecuteA(NULL, "open", g_config.url, NULL, NULL, SW_SHOWNORMAL);
                    break;

                case IDM_TOGGLE_PAUSE: {
                    SyncthingSnapshot snap;
                    syncthing_copy_snapshot(&g_client, &snap);
                    if (snap.is_paused) {
                        syncthing_resume(&g_client);
                    } else {
                        syncthing_pause(&g_client);
                    }
                    ui_flyout_refresh(&g_flyout);
                    break;
                }

                case IDM_RELOAD_CONFIG:
                    config_load(&g_config);
                    ui_bubble_show(&g_bubble, "Syncthing Tray", "Configuration config.ini rechargée.", 0, 2000);
                    break;

                case IDM_ABOUT:
                    MessageBoxW(hWnd,
                        L"Syncthing Tray (Win32 MinGW64 en C pur)\n\n"
                        L"Application ultra-légère sans dépendance externe.\n"
                        L"- Support natif Unicode complet (UTF-8 / UTF-16)\n"
                        L"- Surveillance en temps réel via l'API intégrée\n"
                        L"- Icône HD haute définition (32-bit ARGB antialiasée)\n"
                        L"- Bulles d'info discrètes sans notification Windows intrusive\n"
                        L"- Panneau volant avec vitesses et contrôle rapide\n"
                        L"- Clé API et réglages définis dans config.ini\n\n"
                        L"Développé avec WinINet, GDI et Shell32.",
                        L"À propos de Syncthing Tray",
                        MB_OK | MB_ICONINFORMATION);
                    break;

                case IDM_EXIT:
                    DestroyWindow(hWnd);
                    break;
            }
            return 0;
        }

        case WM_DESTROY: {
            g_bWorkerRunning = FALSE;
            if (g_hWorkerThread) {
                WaitForSingleObject(g_hWorkerThread, 2000);
                CloseHandle(g_hWorkerThread);
                g_hWorkerThread = NULL;
            }

            ui_bubble_cleanup(&g_bubble);
            ui_flyout_cleanup(&g_flyout);
            tray_cleanup(&g_tray);
            syncthing_client_close(&g_client);
            PostQuitMessage(0);
            return 0;
        }

        default:
            return DefWindowProcA(hWnd, msg, wParam, lParam);
    }
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Point d'entree standard WinMain (Subsystem: Windows)                       */
/* ------------------------------------------------------------------------- */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;

    /* 1. Verifier l'instance unique via un Mutex systeme */
    HANDLE hMutex = CreateMutexA(NULL, TRUE, "SyncthingTray_SingleInstance_Mutex_9981");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxA(NULL, "Syncthing Tray est deja en cours d'execution dans la barre des taches.", "Information", MB_OK | MB_ICONINFORMATION);
        if (hMutex) CloseHandle(hMutex);
        return 0;
    }

    /* 2. Initialiser les controles communs Windows */
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icex);

    /* 3. Charger la configuration ini */
    config_load(&g_config);

    /* 4. Initialiser le client API Syncthing */
    if (!syncthing_client_init(&g_client, &g_config)) {
        /* L'application continue pour permettre a l'utilisateur de corriger son config.ini */
    }

    /* 5. Enregistrer la classe de fenetre hote invisible */
    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = MAIN_WND_CLASS;
    RegisterClassExA(&wc);

    /* 6. Creer la fenetre hote */
    HWND hWnd = CreateWindowExA(
        0,
        MAIN_WND_CLASS,
        "SyncthingTrayHost",
        0, 0, 0, 0, 0,
        HWND_MESSAGE, NULL, hInstance, NULL
    );

    if (!hWnd) {
        if (hMutex) CloseHandle(hMutex);
        return 1;
    }

    /* 7. Boucle des messages Windows */
    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    if (hMutex) {
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
    }

    return (int)msg.wParam;
}
