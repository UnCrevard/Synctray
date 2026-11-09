/**
 * @file tray.c
 * @brief Implementation de l'icone du system tray et des infobulles Windows
 */
#include "tray.h"
#include <stdio.h>

/* Creation procedurale d'une icone GDI 16x16 de haute qualite en memoire */
static HICON create_colored_tray_icon(COLORREF primary_color, COLORREF accent_color, int shape_type) {
    HDC hdcScreen = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    HDC hdcMask = CreateCompatibleDC(hdcScreen);

    int width = 16;
    int height = 16;

    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    VOID* pvBits = NULL;
    HBITMAP hbmColor = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &pvBits, NULL, 0);
    HBITMAP hbmMask = CreateBitmap(width, height, 1, 1, NULL);

    HBITMAP hOldColor = (HBITMAP)SelectObject(hdcMem, hbmColor);
    HBITMAP hOldMask = (HBITMAP)SelectObject(hdcMask, hbmMask);

    /* Remplir le masque en blanc (1 = transparent) */
    RECT rc = {0, 0, width, height};
    FillRect(hdcMask, &rc, (HBRUSH)GetStockObject(WHITE_BRUSH));

    /* Fond noir transparent pour la couleur */
    FillRect(hdcMem, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));

    /* Masque opaque pour la forme circulaire (0 = opaque) */
    HBRUSH hMaskBlack = (HBRUSH)GetStockObject(BLACK_BRUSH);
    SelectObject(hdcMask, hMaskBlack);
    SelectObject(hdcMask, GetStockObject(NULL_PEN));
    Ellipse(hdcMask, 1, 1, 15, 15);

    /* Dessiner la forme coloree dans hdcMem */
    HBRUSH hBrushMain = CreateSolidBrush(primary_color);
    HPEN hPenAccent = CreatePen(PS_SOLID, 1, accent_color);
    SelectObject(hdcMem, hBrushMain);
    SelectObject(hdcMem, hPenAccent);

    Ellipse(hdcMem, 1, 1, 15, 15);

    if (shape_type == 0) {
        /* Idle: Coche au centre */
        HPEN hCheckPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        SelectObject(hdcMem, hCheckPen);
        MoveToEx(hdcMem, 4, 8, NULL);
        LineTo(hdcMem, 7, 11);
        LineTo(hdcMem, 12, 5);
        DeleteObject(hCheckPen);
    } else if (shape_type == 1) {
        /* Syncing: Deux fleches / points rotatifs */
        HBRUSH hWhiteBrush = (HBRUSH)GetStockObject(WHITE_BRUSH);
        SelectObject(hdcMem, hWhiteBrush);
        SelectObject(hdcMem, GetStockObject(NULL_PEN));
        Ellipse(hdcMem, 4, 4, 7, 7);
        Ellipse(hdcMem, 9, 9, 12, 12);
    } else if (shape_type == 2) {
        /* Error: Point d'exclamation blanc */
        HPEN hWhitePen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        SelectObject(hdcMem, hWhitePen);
        MoveToEx(hdcMem, 8, 4, NULL);
        LineTo(hdcMem, 8, 9);
        SetPixel(hdcMem, 8, 11, RGB(255, 255, 255));
        DeleteObject(hWhitePen);
    } else if (shape_type == 3) {
        /* Paused: Deux barres verticales de pause */
        HBRUSH hWhiteBrush = (HBRUSH)GetStockObject(WHITE_BRUSH);
        SelectObject(hdcMem, hWhiteBrush);
        RECT r1 = {5, 4, 7, 12};
        RECT r2 = {9, 4, 11, 12};
        FillRect(hdcMem, &r1, hWhiteBrush);
        FillRect(hdcMem, &r2, hWhiteBrush);
    }

    SelectObject(hdcMem, hOldColor);
    SelectObject(hdcMask, hOldMask);

    ICONINFO ii = {0};
    ii.fIcon = TRUE;
    ii.xHotspot = 0;
    ii.yHotspot = 0;
    ii.hbmMask = hbmMask;
    ii.hbmColor = hbmColor;

    HICON hIcon = CreateIconIndirect(&ii);

    DeleteObject(hbmColor);
    DeleteObject(hbmMask);
    DeleteObject(hBrushMain);
    DeleteObject(hPenAccent);
    DeleteDC(hdcMem);
    DeleteDC(hdcMask);
    ReleaseDC(NULL, hdcScreen);

    return hIcon;
}

BOOL tray_init(TrayManager* tray, HWND hWnd, HINSTANCE hInst) {
    if (!tray || !hWnd) return FALSE;
    memset(tray, 0, sizeof(TrayManager));

    tray->hWnd = hWnd;
    tray->hInstance = hInst;

    /* Generer les icones materielles 16x16 */
    /* Idle: Bleu Syncthing #1288FF avec bordure cyan */
    tray->hIconIdle = create_colored_tray_icon(RGB(18, 136, 255), RGB(56, 189, 248), 0);
    /* Syncing: Ambre #F59E0B */
    tray->hIconSyncing = create_colored_tray_icon(RGB(245, 158, 11), RGB(251, 191, 36), 1);
    /* Error: Rouge vif #EF4444 */
    tray->hIconError = create_colored_tray_icon(RGB(239, 68, 68), RGB(248, 113, 113), 2);
    /* Paused: Gris ardoise #64748B */
    tray->hIconPaused = create_colored_tray_icon(RGB(100, 116, 139), RGB(148, 163, 184), 3);

    tray->nid.cbSize = sizeof(NOTIFYICONDATAA);
    tray->nid.hWnd = hWnd;
    tray->nid.uID = ID_TRAY_ICON;
    tray->nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_INFO;
    tray->nid.uCallbackMessage = WM_TRAYICON;
    tray->nid.hIcon = tray->hIconIdle;
    strncpy(tray->nid.szTip, "Syncthing Tray - Initialisation...", sizeof(tray->nid.szTip) - 1);

    BOOL res = Shell_NotifyIconA(NIM_ADD, &tray->nid);
    if (res) {
        tray->isVisible = 1;
        tray->currentState = ST_STATE_IDLE;
    }
    return res;
}

void tray_cleanup(TrayManager* tray) {
    if (!tray) return;

    if (tray->isVisible) {
        Shell_NotifyIconA(NIM_DELETE, &tray->nid);
        tray->isVisible = 0;
    }

    if (tray->hIconIdle) DestroyIcon(tray->hIconIdle);
    if (tray->hIconSyncing) DestroyIcon(tray->hIconSyncing);
    if (tray->hIconError) DestroyIcon(tray->hIconError);
    if (tray->hIconPaused) DestroyIcon(tray->hIconPaused);
}

void tray_update_state(TrayManager* tray, SyncthingGlobalState state, double down_rate, double up_rate) {
    if (!tray || !tray->isVisible) return;

    tray->currentState = state;
    tray->nid.uFlags = NIF_ICON | NIF_TIP;

    switch (state) {
        case ST_STATE_SYNCING:
            tray->nid.hIcon = tray->hIconSyncing;
            snprintf(tray->nid.szTip, sizeof(tray->nid.szTip),
                     "Syncthing - Synchronisation\nDown: %.1f Ko/s | Up: %.1f Ko/s",
                     down_rate / 1024.0, up_rate / 1024.0);
            break;

        case ST_STATE_ERROR:
            tray->nid.hIcon = tray->hIconError;
            strncpy(tray->nid.szTip, "Syncthing - Erreur de synchronisation detectee", sizeof(tray->nid.szTip) - 1);
            break;

        case ST_STATE_PAUSED:
            tray->nid.hIcon = tray->hIconPaused;
            strncpy(tray->nid.szTip, "Syncthing - Synchronisation en pause", sizeof(tray->nid.szTip) - 1);
            break;

        case ST_STATE_OFFLINE:
            tray->nid.hIcon = tray->hIconError;
            strncpy(tray->nid.szTip, "Syncthing - Impossible de joindre l'API locale", sizeof(tray->nid.szTip) - 1);
            break;

        case ST_STATE_IDLE:
        default:
            tray->nid.hIcon = tray->hIconIdle;
            strncpy(tray->nid.szTip, "Syncthing Tray - Synchronise a jour", sizeof(tray->nid.szTip) - 1);
            break;
    }

    Shell_NotifyIconA(NIM_MODIFY, &tray->nid);
}

void tray_show_balloon(TrayManager* tray, const char* title, const char* message, DWORD info_flags, UINT timeout_ms) {
    if (!tray || !tray->isVisible || !title || !message) return;

    tray->nid.uFlags = NIF_INFO;
    tray->nid.dwInfoFlags = info_flags; /* NIIF_INFO, NIIF_WARNING, NIIF_ERROR */
    tray->nid.uTimeout = timeout_ms;

    strncpy(tray->nid.szInfoTitle, title, sizeof(tray->nid.szInfoTitle) - 1);
    tray->nid.szInfoTitle[sizeof(tray->nid.szInfoTitle) - 1] = '\0';

    strncpy(tray->nid.szInfo, message, sizeof(tray->nid.szInfo) - 1);
    tray->nid.szInfo[sizeof(tray->nid.szInfo) - 1] = '\0';

    Shell_NotifyIconA(NIM_MODIFY, &tray->nid);
}

void tray_show_context_menu(TrayManager* tray, int is_paused) {
    if (!tray || !tray->hWnd) return;

    POINT pt;
    GetCursorPos(&pt);

    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    AppendMenuA(hMenu, MF_STRING, IDM_OPEN_WEBUI, "Ouvrir Syncthing Web UI");
    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);

    if (is_paused) {
        AppendMenuA(hMenu, MF_STRING, IDM_TOGGLE_PAUSE, "Reprendre la synchronisation");
    } else {
        AppendMenuA(hMenu, MF_STRING, IDM_TOGGLE_PAUSE, "Suspendre la synchronisation");
    }

    AppendMenuA(hMenu, MF_STRING, IDM_RELOAD_CONFIG, "Recharger la configuration (config.ini)");
    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hMenu, MF_STRING, IDM_ABOUT, "A propos de Syncthing Tray");
    AppendMenuA(hMenu, MF_STRING, IDM_EXIT, "Quitter");

    /* Indispensable sous Windows pour forcer le menu a disparaitre si on clique a cote */
    SetForegroundWindow(tray->hWnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_RIGHTALIGN,
                   pt.x, pt.y, 0, tray->hWnd, NULL);
    PostMessageA(tray->hWnd, WM_NULL, 0, 0);

    DestroyMenu(hMenu);
}
