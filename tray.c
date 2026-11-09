/**
 * @file tray.c
 * @brief Implementation de l'icone haute definition du system tray (32-bit ARGB antialiasee)
 */
#include "tray.h"
#include <stdio.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Creation procedurale d'une icone haute resolution (32x32 ou 48x48) en 32-bit ARGB avec antialiasing */
static HICON create_hd_tray_icon(COLORREF primary_color, COLORREF accent_color, int shape_type, int size) {
    if (size < 32) size = 32;

    HDC hdcScreen = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);

    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size;
    bmi.bmiHeader.biHeight = -size; /* Top-down pour un indexage simple des pixels y * width + x */
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    DWORD* pPixels = NULL;
    HBITMAP hbmColor = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, (void**)&pPixels, NULL, 0);
    if (!hbmColor || !pPixels) {
        if (hdcMem) DeleteDC(hdcMem);
        ReleaseDC(NULL, hdcScreen);
        return NULL;
    }

    /* Masque 1-bit monochrome requis par CreateIconIndirect */
    HBITMAP hbmMask = CreateBitmap(size, size, 1, 1, NULL);

    BYTE rMain = GetRValue(primary_color);
    BYTE gMain = GetGValue(primary_color);
    BYTE bMain = GetBValue(primary_color);

    BYTE rAcc = GetRValue(accent_color);
    BYTE gAcc = GetGValue(accent_color);
    BYTE bAcc = GetBValue(accent_color);

    float center = (float)size / 2.0f;
    float outer_radius = center - 1.2f;
    float ring_thickness = (size >= 48) ? 3.0f : 2.0f;
    float inner_radius = outer_radius - ring_thickness;

    /* Rasterisation haute precision avec lissage sous-pixel (antialiasing) */
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float dx = ((float)x + 0.5f) - center;
            float dy = ((float)y + 0.5f) - center;
            float dist = sqrtf(dx * dx + dy * dy);

            int idx = y * size + x;

            if (dist > outer_radius + 0.8f) {
                /* Totalement transparent */
                pPixels[idx] = 0x00000000;
            } else {
                /* Calcul de la transparence alpha sur le pourtour exterieur */
                float alpha = 1.0f;
                if (dist > outer_radius - 0.8f) {
                    alpha = (outer_radius + 0.8f - dist) / 1.6f;
                    if (alpha < 0.0f) alpha = 0.0f;
                    if (alpha > 1.0f) alpha = 1.0f;
                }

                BYTE curR, curG, curB;
                if (dist >= inner_radius) {
                    /* Anneau exterieur d'accentuation */
                    curR = rAcc;
                    curG = gAcc;
                    curB = bAcc;
                } else {
                    /* Corps interieur du disque */
                    curR = rMain;
                    curG = gMain;
                    curB = bMain;
                }

                DWORD aVal = (DWORD)(alpha * 255.0f);
                /* Pre-multiplication alpha standard Win32 32-bit ARGB */
                DWORD rVal = (DWORD)(curR * alpha);
                DWORD gVal = (DWORD)(curG * alpha);
                DWORD bVal = (DWORD)(curB * alpha);

                pPixels[idx] = (aVal << 24) | (rVal << 16) | (gVal << 8) | bVal;
            }
        }
    }

    /* Dessin des glyphes vectoriels haute definition par-dessus */
    HBITMAP hOldBm = (HBITMAP)SelectObject(hdcMem, hbmColor);
    SetBkMode(hdcMem, TRANSPARENT);

    int penWidth = (size >= 48) ? 4 : (size >= 32 ? 3 : 2);

    if (shape_type == 0) {
        /* Idle : Coche blanche nette */
        HPEN hWhitePen = CreatePen(PS_SOLID, penWidth, RGB(255, 255, 255));
        HPEN hOldPen = (HPEN)SelectObject(hdcMem, hWhitePen);

        int cx = size / 2;
        int cy = size / 2;
        int s = size / 4;

        MoveToEx(hdcMem, cx - s, cy, NULL);
        LineTo(hdcMem, cx - s / 3, cy + (s * 3) / 4);
        LineTo(hdcMem, cx + s, cy - s / 2);

        SelectObject(hdcMem, hOldPen);
        DeleteObject(hWhitePen);
    } else if (shape_type == 1) {
        /* Syncing : Deux anneaux/points de rotation */
        HBRUSH hWhiteBrush = (HBRUSH)GetStockObject(WHITE_BRUSH);
        SelectObject(hdcMem, hWhiteBrush);
        SelectObject(hdcMem, GetStockObject(NULL_PEN));

        int cx = size / 2;
        int cy = size / 2;
        int r = (size >= 48) ? 5 : (size >= 32 ? 4 : 3);
        int offset = size / 4;

        Ellipse(hdcMem, cx - offset - r, cy - offset - r, cx - offset + r, cy - offset + r);
        Ellipse(hdcMem, cx + offset - r, cy + offset - r, cx + offset + r, cy + offset + r);
    } else if (shape_type == 2) {
        /* Error : Point d'exclamation blanc epais */
        HPEN hWhitePen = CreatePen(PS_SOLID, penWidth, RGB(255, 255, 255));
        HPEN hOldPen = (HPEN)SelectObject(hdcMem, hWhitePen);

        int cx = size / 2;
        int topY = size / 4;
        int botY = (size * 5) / 8;

        MoveToEx(hdcMem, cx, topY, NULL);
        LineTo(hdcMem, cx, botY);

        SelectObject(hdcMem, hOldPen);
        DeleteObject(hWhitePen);

        HBRUSH hWhiteBrush = (HBRUSH)GetStockObject(WHITE_BRUSH);
        SelectObject(hdcMem, hWhiteBrush);
        SelectObject(hdcMem, GetStockObject(NULL_PEN));
        int dotR = (penWidth / 2) + 1;
        int dotY = (size * 3) / 4 + 1;
        Ellipse(hdcMem, cx - dotR, dotY - dotR, cx + dotR, dotY + dotR);
    } else if (shape_type == 3) {
        /* Paused : Deux barres verticales de pause nettes */
        HBRUSH hWhiteBrush = (HBRUSH)GetStockObject(WHITE_BRUSH);
        SelectObject(hdcMem, hWhiteBrush);
        SelectObject(hdcMem, GetStockObject(NULL_PEN));

        int barW = (size >= 48) ? 4 : 3;
        int barH = size / 2;
        int topY = size / 4;
        int cx = size / 2;
        int gap = (size >= 48) ? 4 : 3;

        RECT r1 = {cx - gap - barW, topY, cx - gap, topY + barH};
        RECT r2 = {cx + gap, topY, cx + gap + barW, topY + barH};
        FillRect(hdcMem, &r1, hWhiteBrush);
        FillRect(hdcMem, &r2, hWhiteBrush);
    }

    SelectObject(hdcMem, hOldBm);

    /* Construction de l'icone avec canal alpha direct */
    ICONINFO ii = {0};
    ii.fIcon = TRUE;
    ii.xHotspot = 0;
    ii.yHotspot = 0;
    ii.hbmMask = hbmMask;
    ii.hbmColor = hbmColor;

    HICON hIcon = CreateIconIndirect(&ii);

    DeleteObject(hbmColor);
    DeleteObject(hbmMask);
    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdcScreen);

    return hIcon;
}

BOOL tray_init(TrayManager* tray, HWND hWnd, HINSTANCE hInst) {
    if (!tray || !hWnd) return FALSE;
    memset(tray, 0, sizeof(TrayManager));

    tray->hWnd = hWnd;
    tray->hInstance = hInst;

    /* Detecter la resolution ideale selon les metriques du systeme (DPI) */
    int cx = GetSystemMetrics(SM_CXSMICON);
    int iconSize = (cx > 0) ? cx : 16;
    if (iconSize < 32) {
        /* Haute resolution 32x32 minimum pour une nettete absolue dans le tray Windows */
        iconSize = 32;
    }
    tray->iconSize = iconSize;

    /* Generation des icones HD avec antialiasing */
    /* Idle: Bleu Syncthing #1288FF avec anneau Cyan #38BDF8 */
    tray->hIconIdle = create_hd_tray_icon(RGB(18, 136, 255), RGB(56, 189, 248), 0, iconSize);
    /* Syncing: Ambre #F59E0B avec anneau dore #FBBF24 */
    tray->hIconSyncing = create_hd_tray_icon(RGB(245, 158, 11), RGB(251, 191, 36), 1, iconSize);
    /* Error: Rouge vif #EF4444 */
    tray->hIconError = create_hd_tray_icon(RGB(239, 68, 68), RGB(248, 113, 113), 2, iconSize);
    /* Paused: Gris ardoise #64748B */
    tray->hIconPaused = create_hd_tray_icon(RGB(100, 116, 139), RGB(148, 163, 184), 3, iconSize);

    tray->nid.cbSize = sizeof(NOTIFYICONDATAA);
    tray->nid.hWnd = hWnd;
    tray->nid.uID = ID_TRAY_ICON;
    /* Remarque capitale : AUCUN flag NIF_INFO ici ! Cela empeche Windows d'envoyer des notifications
       intrusives et d'encombrer le Centre de notifications Windows. */
    tray->nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    tray->nid.uCallbackMessage = WM_TRAYICON;
    tray->nid.hIcon = tray->hIconIdle;
    strncpy(tray->nid.szTip, "Syncthing Tray - Synchronise", sizeof(tray->nid.szTip) - 1);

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

    if (tray->hIconIdle)    DestroyIcon(tray->hIconIdle);
    if (tray->hIconSyncing) DestroyIcon(tray->hIconSyncing);
    if (tray->hIconError)   DestroyIcon(tray->hIconError);
    if (tray->hIconPaused)  DestroyIcon(tray->hIconPaused);
}

void tray_update_state(TrayManager* tray, SyncthingGlobalState state, double down_rate, double up_rate) {
    if (!tray || !tray->isVisible) return;

    tray->currentState = state;
    tray->nid.uFlags = NIF_ICON | NIF_TIP;

    switch (state) {
        case ST_STATE_SYNCING:
            tray->nid.hIcon = tray->hIconSyncing;
            snprintf(tray->nid.szTip, sizeof(tray->nid.szTip),
                     "Syncthing - Synchronisation\nRecep: %.1f Ko/s | Envoi: %.1f Ko/s",
                     down_rate / 1024.0, up_rate / 1024.0);
            break;

        case ST_STATE_ERROR:
            tray->nid.hIcon = tray->hIconError;
            strncpy(tray->nid.szTip, "Syncthing - Probleme de synchronisation detecte", sizeof(tray->nid.szTip) - 1);
            break;

        case ST_STATE_PAUSED:
            tray->nid.hIcon = tray->hIconPaused;
            strncpy(tray->nid.szTip, "Syncthing - Synchronisation suspendue (Pause)", sizeof(tray->nid.szTip) - 1);
            break;

        case ST_STATE_OFFLINE:
            tray->nid.hIcon = tray->hIconError;
            strncpy(tray->nid.szTip, "Syncthing - Hors ligne (API inaccessible)", sizeof(tray->nid.szTip) - 1);
            break;

        case ST_STATE_IDLE:
        default:
            tray->nid.hIcon = tray->hIconIdle;
            strncpy(tray->nid.szTip, "Syncthing Tray - Synchronise et a jour", sizeof(tray->nid.szTip) - 1);
            break;
    }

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

    SetForegroundWindow(tray->hWnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_RIGHTALIGN,
                   pt.x, pt.y, 0, tray->hWnd, NULL);
    PostMessageA(tray->hWnd, WM_NULL, 0, 0);

    DestroyMenu(hMenu);
}
