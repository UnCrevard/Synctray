/**
 * @file ui_flyout.c
 * @brief Implementation du panneau volant Win32 sans scintillement (Double-Buffering GDI)
 */
#include "ui_flyout.h"
#include <stdio.h>
#include <shellapi.h>

#define FLYOUT_CLASS_NAME "SyncthingFlyoutWindowClass"

/* Couleurs de l'interface moderne (Theme sombre Windows 11) */
#define COLOR_BG          RGB(24, 24, 27)    /* #18181b */
#define COLOR_CARD_BG     RGB(32, 32, 36)    /* #202024 */
#define COLOR_BORDER      RGB(50, 50, 56)    /* #323238 */
#define COLOR_TEXT_WHITE  RGB(244, 244, 245) /* #f4f4f5 */
#define COLOR_TEXT_MUTED  RGB(161, 161, 170) /* #a1a1aa */
#define COLOR_ACCENT_BLUE RGB(18, 136, 255)  /* #1288ff */
#define COLOR_GREEN       RGB(34, 197, 94)   /* #22c55e */
#define COLOR_AMBER       RGB(245, 158, 11)  /* #f59e0b */
#define COLOR_RED         RGB(239, 68, 68)   /* #ef4444 */
#define COLOR_BTN_BG      RGB(45, 45, 52)    /* #2d2d34 */
#define COLOR_BTN_HOVER   RGB(60, 60, 70)    /* #3c3c46 */

static LRESULT CALLBACK FlyoutWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static void format_speed(double bytes_per_sec, char* out, size_t max_len) {
    if (bytes_per_sec >= 1024.0 * 1024.0) {
        snprintf(out, max_len, "%.1f Mo/s", bytes_per_sec / (1024.0 * 1024.0));
    } else if (bytes_per_sec >= 1024.0) {
        snprintf(out, max_len, "%.1f Ko/s", bytes_per_sec / 1024.0);
    } else {
        snprintf(out, max_len, "%.0f o/s", bytes_per_sec);
    }
}

static void draw_rounded_rect(HDC hdc, RECT* r, int radius, COLORREF fillColor, COLORREF borderColor) {
    HBRUSH hBrush = CreateSolidBrush(fillColor);
    HPEN hPen = CreatePen(PS_SOLID, 1, borderColor);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    RoundRect(hdc, r->left, r->top, r->right, r->bottom, radius, radius);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);
}

BOOL ui_flyout_init(FlyoutWindow* flyout, HINSTANCE hInst, SyncthingClient* client) {
    if (!flyout || !client) return FALSE;
    memset(flyout, 0, sizeof(FlyoutWindow));

    flyout->hInstance = hInst;
    flyout->pClient = client;

    /* Enregistrement de la classe de fenetre avec ombre portée Windows */
    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DROPSHADOW;
    wc.lpfnWndProc = FlyoutWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL; /* Pas de fond standard pour eviter le scintillement */
    wc.lpszClassName = FLYOUT_CLASS_NAME;

    RegisterClassExA(&wc);

    /* Creation de la fenetre popup sans bordure standard */
    flyout->hWnd = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        FLYOUT_CLASS_NAME,
        "Syncthing Flyout",
        WS_POPUP,
        0, 0, FLYOUT_WIDTH, FLYOUT_HEIGHT,
        NULL, NULL, hInst, flyout
    );

    if (!flyout->hWnd) return FALSE;

    /* Polices d'ecriture modernes */
    flyout->hFontTitle = CreateFontA(17, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    flyout->hFontRegular = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    flyout->hFontBold = CreateFontA(14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    flyout->hFontMono = CreateFontA(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Consolas");

    flyout->hFontSmall = CreateFontA(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    return TRUE;
}

void ui_flyout_cleanup(FlyoutWindow* flyout) {
    if (!flyout) return;

    if (flyout->hWnd) {
        DestroyWindow(flyout->hWnd);
        flyout->hWnd = NULL;
    }

    if (flyout->hFontTitle) DeleteObject(flyout->hFontTitle);
    if (flyout->hFontRegular) DeleteObject(flyout->hFontRegular);
    if (flyout->hFontBold) DeleteObject(flyout->hFontBold);
    if (flyout->hFontMono) DeleteObject(flyout->hFontMono);
    if (flyout->hFontSmall) DeleteObject(flyout->hFontSmall);
}

void ui_flyout_toggle(FlyoutWindow* flyout) {
    if (!flyout || !flyout->hWnd) return;

    if (flyout->isVisible) {
        ShowWindow(flyout->hWnd, SW_HIDE);
        flyout->isVisible = 0;
        return;
    }

    /* Calcul de la position optimale au-dessus du tray */
    POINT pt;
    GetCursorPos(&pt);

    RECT workArea;
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &workArea, 0);

    int x = pt.x - (FLYOUT_WIDTH / 2);
    int y = workArea.bottom - FLYOUT_HEIGHT - 12;

    /* Garder la fenetre a l'interieur de l'ecran */
    if (x + FLYOUT_WIDTH > workArea.right - 10) {
        x = workArea.right - FLYOUT_WIDTH - 10;
    }
    if (x < workArea.left + 10) {
        x = workArea.left + 10;
    }

    /* Si la barre des taches est en haut */
    if (workArea.top > 20) {
        y = workArea.top + 12;
    }

    SetWindowPos(flyout->hWnd, HWND_TOPMOST, x, y, FLYOUT_WIDTH, FLYOUT_HEIGHT, SWP_SHOWWINDOW);
    SetForegroundWindow(flyout->hWnd);
    flyout->isVisible = 1;
    InvalidateRect(flyout->hWnd, NULL, TRUE);
}

void ui_flyout_refresh(FlyoutWindow* flyout) {
    if (flyout && flyout->hWnd && flyout->isVisible) {
        InvalidateRect(flyout->hWnd, NULL, FALSE);
    }
}

static void render_flyout(FlyoutWindow* flyout, HDC hdc) {
    RECT clientRect = {0, 0, FLYOUT_WIDTH, FLYOUT_HEIGHT};

    /* Copie locale du snapshot Syncthing */
    SyncthingSnapshot snap;
    syncthing_copy_snapshot(flyout->pClient, &snap);

    /* Fond principal avec bordure subtile */
    draw_rounded_rect(hdc, &clientRect, 12, COLOR_BG, COLOR_BORDER);

    SetBkMode(hdc, TRANSPARENT);

    /* ------------------------------------------------------------- */
    /* 1. En-tête : Titre & Statut                                   */
    /* ------------------------------------------------------------- */
    SelectObject(hdc, flyout->hFontTitle);
    SetTextColor(hdc, COLOR_TEXT_WHITE);
    TextOutA(hdc, 20, 18, "Syncthing", 9);

    /* Indicateur d'etat */
    COLORREF statusDotColor = COLOR_GREEN;
    const char* statusText = "Synchronise";

    switch (snap.global_state) {
        case ST_STATE_SYNCING:
            statusDotColor = COLOR_AMBER;
            statusText = "Synchronisation en cours";
            break;
        case ST_STATE_ERROR:
            statusDotColor = COLOR_RED;
            statusText = "Erreur de synchro";
            break;
        case ST_STATE_PAUSED:
            statusDotColor = COLOR_TEXT_MUTED;
            statusText = "En pause";
            break;
        case ST_STATE_OFFLINE:
            statusDotColor = COLOR_RED;
            statusText = "Hors ligne";
            break;
        case ST_STATE_IDLE:
        default:
            statusDotColor = COLOR_GREEN;
            statusText = "A jour";
            break;
    }

    /* Pastille coloree */
    HBRUSH hDotBrush = CreateSolidBrush(statusDotColor);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hDotBrush);
    SelectObject(hdc, GetStockObject(NULL_PEN));
    Ellipse(hdc, FLYOUT_WIDTH - 150, 24, FLYOUT_WIDTH - 142, 32);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hDotBrush);

    SelectObject(hdc, flyout->hFontSmall);
    SetTextColor(hdc, statusDotColor);
    TextOutA(hdc, FLYOUT_WIDTH - 136, 20, statusText, (int)strlen(statusText));

    /* Separateur */
    HPEN hSepPen = CreatePen(PS_SOLID, 1, COLOR_BORDER);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hSepPen);
    MoveToEx(hdc, 20, 48, NULL);
    LineTo(hdc, FLYOUT_WIDTH - 20, 48);

    /* ------------------------------------------------------------- */
    /* 2. Debits de transfert & Actions                              */
    /* ------------------------------------------------------------- */
    RECT speedCard = {20, 58, FLYOUT_WIDTH - 20, 114};
    draw_rounded_rect(hdc, &speedCard, 8, COLOR_CARD_BG, COLOR_BORDER);

    char downStr[32], upStr[32];
    format_speed(snap.download_rate_bps, downStr, sizeof(downStr));
    format_speed(snap.upload_rate_bps, upStr, sizeof(upStr));

    /* Download */
    SelectObject(hdc, flyout->hFontSmall);
    SetTextColor(hdc, COLOR_TEXT_MUTED);
    TextOutA(hdc, 34, 68, "Reception", 9);

    SelectObject(hdc, flyout->hFontMono);
    SetTextColor(hdc, COLOR_GREEN);
    TextOutA(hdc, 34, 86, downStr, (int)strlen(downStr));

    /* Upload */
    SelectObject(hdc, flyout->hFontSmall);
    SetTextColor(hdc, COLOR_TEXT_MUTED);
    TextOutA(hdc, (FLYOUT_WIDTH / 2) + 10, 68, "Envoi", 5);

    SelectObject(hdc, flyout->hFontMono);
    SetTextColor(hdc, COLOR_ACCENT_BLUE);
    TextOutA(hdc, (FLYOUT_WIDTH / 2) + 10, 86, upStr, (int)strlen(upStr));

    /* Boutons d'action */
    flyout->btnPauseRect.left = 20;
    flyout->btnPauseRect.top = 124;
    flyout->btnPauseRect.right = (FLYOUT_WIDTH / 2) - 6;
    flyout->btnPauseRect.bottom = 156;

    flyout->btnWebUIRect.left = (FLYOUT_WIDTH / 2) + 6;
    flyout->btnWebUIRect.top = 124;
    flyout->btnWebUIRect.right = FLYOUT_WIDTH - 20;
    flyout->btnWebUIRect.bottom = 156;

    COLORREF btnPauseBg = flyout->isHoverPause ? COLOR_BTN_HOVER : COLOR_BTN_BG;
    COLORREF btnWebBg = flyout->isHoverWebUI ? COLOR_BTN_HOVER : COLOR_BTN_BG;

    draw_rounded_rect(hdc, &flyout->btnPauseRect, 6, btnPauseBg, COLOR_BORDER);
    draw_rounded_rect(hdc, &flyout->btnWebUIRect, 6, btnWebBg, COLOR_BORDER);

    SelectObject(hdc, flyout->hFontSmall);
    SetTextColor(hdc, COLOR_TEXT_WHITE);

    const char* pauseLabel = snap.is_paused ? "Reprendre synchro" : "Mettre en pause";
    DrawTextA(hdc, pauseLabel, -1, &flyout->btnPauseRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    DrawTextA(hdc, "Ouvrir Web UI", -1, &flyout->btnWebUIRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    /* ------------------------------------------------------------- */
    /* 3. Dossiers Partagés                                          */
    /* ------------------------------------------------------------- */
    SelectObject(hdc, flyout->hFontBold);
    SetTextColor(hdc, COLOR_TEXT_WHITE);
    TextOutA(hdc, 20, 170, "Dossiers surveilles", 19);

    int folderY = 194;
    int maxFoldersShow = snap.folder_count > 3 ? 3 : snap.folder_count;

    if (snap.folder_count == 0) {
        SelectObject(hdc, flyout->hFontSmall);
        SetTextColor(hdc, COLOR_TEXT_MUTED);
        TextOutA(hdc, 20, folderY, "Aucun dossier charge ou API hors ligne", 38);
        folderY += 28;
    } else {
        for (int i = 0; i < maxFoldersShow; i++) {
            RECT fRect = {20, folderY, FLYOUT_WIDTH - 20, folderY + 28};
            draw_rounded_rect(hdc, &fRect, 6, COLOR_CARD_BG, COLOR_BORDER);

            SelectObject(hdc, flyout->hFontSmall);
            SetTextColor(hdc, COLOR_TEXT_WHITE);
            TextOutA(hdc, 30, folderY + 6, snap.folders[i].label, (int)strlen(snap.folders[i].label));

            /* Barre de progression GDI */
            int barWidth = 70;
            int barHeight = 6;
            int barX = FLYOUT_WIDTH - 105;
            int barY = folderY + 11;

            RECT barBg = {barX, barY, barX + barWidth, barY + barHeight};
            draw_rounded_rect(hdc, &barBg, 3, RGB(50, 50, 58), RGB(60, 60, 70));

            int fillW = (int)((snap.folders[i].completion_pct / 100.0) * barWidth);
            if (fillW > 0) {
                RECT barFill = {barX, barY, barX + fillW, barY + barHeight};
                draw_rounded_rect(hdc, &barFill, 3, COLOR_GREEN, COLOR_GREEN);
            }

            folderY += 34;
        }
    }

    /* ------------------------------------------------------------- */
    /* 4. Derniers Fichiers Synchronisés                             */
    /* ------------------------------------------------------------- */
    folderY += 6;
    SelectObject(hdc, flyout->hFontBold);
    SetTextColor(hdc, COLOR_TEXT_WHITE);
    TextOutA(hdc, 20, folderY, "Fichiers recents & Alertes", 26);

    folderY += 24;

    if (snap.recent_count == 0) {
        SelectObject(hdc, flyout->hFontSmall);
        SetTextColor(hdc, COLOR_TEXT_MUTED);
        TextOutA(hdc, 20, folderY + 10, "En attente d'evenements Syncthing...", 36);
    } else {
        int maxFiles = snap.recent_count > 5 ? 5 : snap.recent_count;
        for (int i = 0; i < maxFiles; i++) {
            RecentSyncedFile* f = &snap.recent_files[i];

            RECT fileRow = {20, folderY, FLYOUT_WIDTH - 20, folderY + 36};
            draw_rounded_rect(hdc, &fileRow, 6, COLOR_CARD_BG, COLOR_BORDER);

            /* Statut : coche verte ou croix rouge */
            COLORREF iconColor = f->is_error ? COLOR_RED : COLOR_GREEN;
            HBRUSH hStatusB = CreateSolidBrush(iconColor);
            SelectObject(hdc, hStatusB);
            SelectObject(hdc, GetStockObject(NULL_PEN));
            Ellipse(hdc, 28, folderY + 14, 36, folderY + 22);
            DeleteObject(hStatusB);

            /* Nom de fichier tronqué */
            SelectObject(hdc, flyout->hFontRegular);
            SetTextColor(hdc, COLOR_TEXT_WHITE);

            char displayName[42];
            strncpy(displayName, f->filename, 40);
            displayName[40] = '\0';
            if (strlen(f->filename) > 38) {
                strcat(displayName, "...");
            }
            TextOutA(hdc, 44, folderY + 4, displayName, (int)strlen(displayName));

            /* Dossier & heure */
            SelectObject(hdc, flyout->hFontSmall);
            SetTextColor(hdc, COLOR_TEXT_MUTED);

            char metaStr[64];
            snprintf(metaStr, sizeof(metaStr), "%s  ·  %s", f->folder, f->time_str);
            TextOutA(hdc, 44, folderY + 19, metaStr, (int)strlen(metaStr));

            folderY += 40;
        }
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hSepPen);
}

static LRESULT CALLBACK FlyoutWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    FlyoutWindow* flyout = (FlyoutWindow*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);

    switch (msg) {
        case WM_CREATE: {
            CREATESTRUCTA* cs = (CREATESTRUCTA*)lParam;
            flyout = (FlyoutWindow*)cs->lpCreateParams;
            SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)flyout);
            return 0;
        }

        case WM_ACTIVATE: {
            /* Perte de focus : masquer automatiquement le panneau volant */
            if (LOWORD(wParam) == WA_INACTIVE && flyout && flyout->isVisible) {
                ShowWindow(hWnd, SW_HIDE);
                flyout->isVisible = 0;
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (!flyout) break;
            POINT pt = {LOWORD(lParam), HIWORD(lParam)};
            int hoverP = PtInRect(&flyout->btnPauseRect, pt);
            int hoverW = PtInRect(&flyout->btnWebUIRect, pt);

            if (hoverP != flyout->isHoverPause || hoverW != flyout->isHoverWebUI) {
                flyout->isHoverPause = hoverP;
                flyout->isHoverWebUI = hoverW;
                InvalidateRect(hWnd, NULL, FALSE);
            }

            /* Suivi pour sortie de curseur */
            TRACKMOUSEEVENT tme = {sizeof(TRACKMOUSEEVENT), TME_LEAVE, hWnd, 0};
            TrackMouseEvent(&tme);
            return 0;
        }

        case WM_MOUSELEAVE: {
            if (flyout) {
                flyout->isHoverPause = 0;
                flyout->isHoverWebUI = 0;
                InvalidateRect(hWnd, NULL, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            if (!flyout) break;
            POINT pt = {LOWORD(lParam), HIWORD(lParam)};

            if (PtInRect(&flyout->btnPauseRect, pt)) {
                SyncthingSnapshot snap;
                syncthing_copy_snapshot(flyout->pClient, &snap);
                if (snap.is_paused) {
                    syncthing_resume(flyout->pClient);
                } else {
                    syncthing_pause(flyout->pClient);
                }
                InvalidateRect(hWnd, NULL, FALSE);
            } else if (PtInRect(&flyout->btnWebUIRect, pt)) {
                ShellExecuteA(NULL, "open", flyout->pClient->config.url, NULL, NULL, SW_SHOWNORMAL);
                ShowWindow(hWnd, SW_HIDE);
                flyout->isVisible = 0;
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdcScreen = BeginPaint(hWnd, &ps);

            /* Double-buffering pour rendu sans scintillement */
            HDC hdcMem = CreateCompatibleDC(hdcScreen);
            HBITMAP hbmMem = CreateCompatibleBitmap(hdcScreen, FLYOUT_WIDTH, FLYOUT_HEIGHT);
            HBITMAP hOldBm = (HBITMAP)SelectObject(hdcMem, hbmMem);

            if (flyout) {
                render_flyout(flyout, hdcMem);
            }

            BitBlt(hdcScreen, 0, 0, FLYOUT_WIDTH, FLYOUT_HEIGHT, hdcMem, 0, 0, SRCCOPY);

            SelectObject(hdcMem, hOldBm);
            DeleteObject(hbmMem);
            DeleteDC(hdcMem);

            EndPaint(hWnd, &ps);
            return 0;
        }

        default:
            return DefWindowProcA(hWnd, msg, wParam, lParam);
    }
    return 0;
}
