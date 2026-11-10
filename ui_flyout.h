/**
 * @file ui_flyout.h
 * @brief Fenetre volante legere personnalisee au-dessus de la barre des taches
 */
#ifndef UI_FLYOUT_H
#define UI_FLYOUT_H

#include <windows.h>
#include "syncthing_api.h"

#define FLYOUT_WIDTH  420
#define FLYOUT_HEIGHT 560

typedef struct {
    HWND hWnd;
    HINSTANCE hInstance;
    SyncthingClient* pClient;
    int isVisible;
    DWORD lastDeactivateTick;
    RECT btnPauseRect;
    RECT btnWebUIRect;
    int isHoverPause;
    int isHoverWebUI;
    int scrollY;
    int maxScrollY;
    HFONT hFontTitle;
    HFONT hFontRegular;
    HFONT hFontBold;
    HFONT hFontSpeedLabel;
    HFONT hFontSpeedValue;
    HFONT hFontMono;
    HFONT hFontSmall;
} FlyoutWindow;

/* Initialisation et enregistrement de la classe de fenetre volante */
BOOL ui_flyout_init(FlyoutWindow* flyout, HINSTANCE hInst, SyncthingClient* client);
void ui_flyout_cleanup(FlyoutWindow* flyout);

/* Affiche ou masque la fenetre au clic sur l'icone du tray */
void ui_flyout_toggle(FlyoutWindow* flyout);

/* Force le rafraichissement visuel de la fenetre */
void ui_flyout_refresh(FlyoutWindow* flyout);

#endif /* UI_FLYOUT_H */
