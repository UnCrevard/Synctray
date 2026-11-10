/**
 * @file ui_bubble.c
 * @brief Implementation de la bulle d'information flottante non-intrusive Unicode
 *
 * Utilise l'API Unicode Windows (DrawTextW, MultiByteToWideChar CP_UTF8)
 * pour un support parfait des accents francais, des caracteres speciaux et des
 * chemins de fichiers internationaux renvoyes par l'API REST Syncthing.
 */
#define WIN32_LEAN_AND_MEAN
#include "ui_bubble.h"
#include <stdio.h>
#include <string.h>

#define BUBBLE_CLASS_NAME "SyncthingBubbleWndClass"
#define TIMER_AUTO_HIDE 101

static InfoBubble* g_activeBubble = NULL;

/* Calcul de l'emplacement au-dessus de la barre des taches (coin inferieur droit) */
static void calculate_bubble_position(int* out_x, int* out_y) {
    /* 1. Detection directe de la barre des taches Windows */
    HWND hwndBar = FindWindowA("Shell_TrayWnd", NULL);
    RECT rcBar = {0};
    BOOL hasBar = FALSE;
    if (hwndBar && IsWindowVisible(hwndBar)) {
        hasBar = GetWindowRect(hwndBar, &rcBar);
    }

    /* 2. Identifier le moniteur correspondant au curseur ou a la barre des taches */
    POINT ptCursor;
    GetCursorPos(&ptCursor);
    HMONITOR hMon = MonitorFromPoint(ptCursor, MONITOR_DEFAULTTONEAREST);
    if (!hMon && hwndBar) {
        hMon = MonitorFromWindow(hwndBar, MONITOR_DEFAULTTOPRIMARY);
    }
    MONITORINFO mi = {0};
    mi.cbSize = sizeof(MONITORINFO);
    GetMonitorInfoA(hMon, &mi);

    int margin = 12;
    int x = mi.rcWork.right - BUBBLE_WIDTH - margin;
    int y = mi.rcWork.bottom - BUBBLE_HEIGHT - margin;

    /* Si la barre des taches est detectee, positionner strictement au-dessus (ou adjacent) */
    if (hasBar) {
        /* Barre en bas (standard) : strictement au-dessus de la barre */
        if (rcBar.top > mi.rcMonitor.top && rcBar.bottom >= mi.rcMonitor.bottom) {
            y = rcBar.top - BUBBLE_HEIGHT - margin;
        }
        /* Barre en haut */
        else if (rcBar.top <= mi.rcMonitor.top && rcBar.bottom < mi.rcMonitor.bottom) {
            y = rcBar.bottom + margin;
        }
        /* Barre a gauche */
        else if (rcBar.left <= mi.rcMonitor.left && rcBar.right < mi.rcMonitor.right) {
            x = rcBar.right + margin;
        }
        /* Barre a droite */
        else if (rcBar.right >= mi.rcMonitor.right && rcBar.left > mi.rcMonitor.left) {
            x = rcBar.left - BUBBLE_WIDTH - margin;
        }
    }

    /* Clamping dans les limites de la zone de travail */
    if (x + BUBBLE_WIDTH > mi.rcWork.right - margin) x = mi.rcWork.right - BUBBLE_WIDTH - margin;
    if (x < mi.rcWork.left + margin) x = mi.rcWork.left + margin;
    if (y + BUBBLE_HEIGHT > mi.rcWork.bottom - margin) y = mi.rcWork.bottom - BUBBLE_HEIGHT - margin;
    if (y < mi.rcWork.top + margin) y = mi.rcWork.top + margin;

    *out_x = x;
    *out_y = y;
}

/* Procedure de fenetre pour la bulle */
static LRESULT CALLBACK BubbleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    InfoBubble* b = g_activeBubble;

    switch (msg) {
        case WM_ERASEBKGND:
            return 1; /* Anti-scintillement */

        case WM_TIMER:
            if (wParam == TIMER_AUTO_HIDE) {
                KillTimer(hWnd, TIMER_AUTO_HIDE);
                ShowWindow(hWnd, SW_HIDE);
                if (b) b->isVisible = 0;
            }
            return 0;

        case WM_LBUTTONUP:
            /* Clic gauche : fermer immediatement la bulle sans gener */
            KillTimer(hWnd, TIMER_AUTO_HIDE);
            ShowWindow(hWnd, SW_HIDE);
            if (b) b->isVisible = 0;
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            if (!hdc) return 0;

            RECT rc;
            GetClientRect(hWnd, &rc);

            /* Double-buffering GDI pour un affichage parfaitement fluide */
            HDC hdcMem = CreateCompatibleDC(hdc);
            HBITMAP hbmMem = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HBITMAP hOldBm = (HBITMAP)SelectObject(hdcMem, hbmMem);

            /* Fond sombre moderne ardoise #18202F */
            HBRUSH hBgBrush = CreateSolidBrush(RGB(24, 32, 47));
            HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(51, 65, 85));
            SelectObject(hdcMem, hBgBrush);
            SelectObject(hdcMem, hBorderPen);
            RoundRect(hdcMem, 0, 0, rc.right, rc.bottom, 12, 12);
            DeleteObject(hBgBrush);
            DeleteObject(hBorderPen);

            /* Selection des couleurs et glyphes selon le type d'action */
            COLORREF badgeColor = RGB(34, 197, 94);   /* Vert par defaut (Reception) */
            COLORREF titleColor = RGB(74, 222, 128);
            const WCHAR* glyphW = L"\x2193";          /* Fleche bas pour Reception */

            if (b) {
                switch (b->type) {
                    case BUBBLE_TYPE_SEND:
                        badgeColor = RGB(14, 165, 233);   /* Bleu ciel pour Envoi */
                        titleColor = RGB(56, 189, 248);
                        glyphW = L"\x2191";               /* Fleche haut */
                        break;
                    case BUBBLE_TYPE_DELETE:
                        badgeColor = RGB(239, 68, 68);    /* Rouge corbeille pour Suppression */
                        titleColor = RGB(248, 113, 113);
                        glyphW = L"\x2715";               /* Croix Unicode */
                        break;
                    case BUBBLE_TYPE_RENAME:
                        badgeColor = RGB(168, 85, 247);   /* Violet pour Renommage */
                        titleColor = RGB(192, 132, 252);
                        glyphW = L"\x21c4";               /* Double fleche droite-gauche */
                        break;
                    case BUBBLE_TYPE_ERROR:
                        badgeColor = RGB(220, 38, 38);    /* Rouge vif pour Erreur */
                        titleColor = RGB(248, 113, 113);
                        glyphW = L"!";
                        break;
                    case BUBBLE_TYPE_RECEIVE:
                    default:
                        badgeColor = RGB(34, 197, 94);    /* Vert emeraude pour Reception */
                        titleColor = RGB(74, 222, 128);
                        glyphW = L"\x2193";               /* Fleche bas */
                        break;
                }
            }

            /* Badge colore a gauche (icone) */
            HBRUSH hBadgeBrush = CreateSolidBrush(badgeColor);
            SelectObject(hdcMem, hBadgeBrush);
            SelectObject(hdcMem, GetStockObject(NULL_PEN));
            RoundRect(hdcMem, 12, 16, 46, 50, 10, 10);
            DeleteObject(hBadgeBrush);

            /* Conversion UTF-8 vers UTF-16 (Unicode natif Windows) */
            WCHAR wTitle[128] = {0};
            WCHAR wMessage[512] = {0};

            if (b && b->title[0]) {
                MultiByteToWideChar(CP_UTF8, 0, b->title, -1, wTitle, 128);
            } else {
                wcscpy(wTitle, L"Syncthing");
            }

            if (b && b->message[0]) {
                MultiByteToWideChar(CP_UTF8, 0, b->message, -1, wMessage, 512);
            }

            /* Glyphe interieur du badge en Unicode pur */
            SetBkMode(hdcMem, TRANSPARENT);
            SetTextColor(hdcMem, RGB(255, 255, 255));
            if (b && b->hFontBadge) {
                HFONT hOldF = (HFONT)SelectObject(hdcMem, b->hFontBadge);
                RECT rcBadge = {12, 16, 46, 50};
                DrawTextW(hdcMem, glyphW, -1, &rcBadge, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(hdcMem, hOldF);
            }

            /* Titre en gras avec DrawTextW */
            if (b && b->hFontTitle) {
                HFONT hOldF = (HFONT)SelectObject(hdcMem, b->hFontTitle);
                SetTextColor(hdcMem, titleColor);
                RECT rcTitle = {56, 12, rc.right - 12, 32};
                DrawTextW(hdcMem, wTitle, -1, &rcTitle,
                          DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                SelectObject(hdcMem, hOldF);
            }

            /* Texte descriptif avec DrawTextW (chemins, accents é, è, ç, à, etc.) */
            if (b && b->hFontText) {
                HFONT hOldF = (HFONT)SelectObject(hdcMem, b->hFontText);
                SetTextColor(hdcMem, RGB(203, 213, 225));
                RECT rcText = {56, 34, rc.right - 12, rc.bottom - 8};
                DrawTextW(hdcMem, wMessage, -1, &rcText,
                          DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX);
                SelectObject(hdcMem, hOldF);
            }

            /* Copie du tampon vers l'ecran */
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, hdcMem, 0, 0, SRCCOPY);

            SelectObject(hdcMem, hOldBm);
            DeleteObject(hbmMem);
            DeleteDC(hdcMem);

            EndPaint(hWnd, &ps);
            return 0;
        }

        default:
            return DefWindowProcA(hWnd, msg, wParam, lParam);
    }
}

BOOL ui_bubble_init(InfoBubble* bubble, HINSTANCE hInst) {
    if (!bubble) return FALSE;
    memset(bubble, 0, sizeof(InfoBubble));
    bubble->hInstance = hInst;
    g_activeBubble = bubble;

    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.lpfnWndProc = BubbleWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = BUBBLE_CLASS_NAME;

    RegisterClassExA(&wc);

    /* Polices Segoe UI avec support complet Unicode ClearType */
    bubble->hFontTitle = CreateFontW(-14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    bubble->hFontText = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    bubble->hFontBadge = CreateFontW(-14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    /* Creation de la fenetre avec WS_EX_NOACTIVATE : ne vole jamais le focus */
    bubble->hWnd = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        BUBBLE_CLASS_NAME,
        "Syncthing Info Bubble",
        WS_POPUP,
        0, 0, BUBBLE_WIDTH, BUBBLE_HEIGHT,
        NULL, NULL, hInst, NULL
    );

    if (bubble->hWnd) {
        HRGN hRgn = CreateRoundRectRgn(0, 0, BUBBLE_WIDTH, BUBBLE_HEIGHT, 12, 12);
        SetWindowRgn(bubble->hWnd, hRgn, TRUE);
    }

    return (bubble->hWnd != NULL);
}

void ui_bubble_cleanup(InfoBubble* bubble) {
    if (!bubble) return;

    if (bubble->hWnd) {
        KillTimer(bubble->hWnd, TIMER_AUTO_HIDE);
        DestroyWindow(bubble->hWnd);
        bubble->hWnd = NULL;
    }

    if (bubble->hFontTitle) { DeleteObject(bubble->hFontTitle); bubble->hFontTitle = NULL; }
    if (bubble->hFontText)  { DeleteObject(bubble->hFontText);  bubble->hFontText = NULL; }
    if (bubble->hFontBadge) { DeleteObject(bubble->hFontBadge); bubble->hFontBadge = NULL; }

    UnregisterClassA(BUBBLE_CLASS_NAME, bubble->hInstance);
    g_activeBubble = NULL;
}

void ui_bubble_show(InfoBubble* bubble, const char* title, const char* message, BubbleType type, UINT duration_ms) {
    if (!bubble || !bubble->hWnd) return;

    bubble->type = type;
    bubble->is_error = (type == BUBBLE_TYPE_ERROR);
    strncpy(bubble->title, title ? title : "Syncthing", sizeof(bubble->title) - 1);
    bubble->title[sizeof(bubble->title) - 1] = '\0';

    strncpy(bubble->message, message ? message : "", sizeof(bubble->message) - 1);
    bubble->message[sizeof(bubble->message) - 1] = '\0';

    int posX = 0, posY = 0;
    calculate_bubble_position(&posX, &posY);

    SetWindowPos(bubble->hWnd, HWND_TOPMOST, posX, posY, BUBBLE_WIDTH, BUBBLE_HEIGHT,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);

    ShowWindow(bubble->hWnd, SW_SHOWNOACTIVATE);
    bubble->isVisible = 1;

    InvalidateRect(bubble->hWnd, NULL, TRUE);
    UpdateWindow(bubble->hWnd);

    KillTimer(bubble->hWnd, TIMER_AUTO_HIDE);
    SetTimer(bubble->hWnd, TIMER_AUTO_HIDE, duration_ms > 0 ? duration_ms : 2500, NULL);
}

void ui_bubble_hide(InfoBubble* bubble) {
    if (!bubble || !bubble->hWnd) return;
    KillTimer(bubble->hWnd, TIMER_AUTO_HIDE);
    ShowWindow(bubble->hWnd, SW_HIDE);
    bubble->isVisible = 0;
}
