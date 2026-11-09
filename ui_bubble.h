/**
 * @file ui_bubble.h
 * @brief Bulle d'information flottante ultra-legere et discrete
 *
 * Contrairement aux notifications Windows standard (Shell_NotifyIcon NIF_INFO / Toasts)
 * qui declenchent des sons systeme et s'accumulent dans le Centre de notifications,
 * cette bulle d'info est une fenetre Win32 autonome (WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW).
 * Elle n'interrompt pas l'utilisateur, ne vole jamais le focus,
 * flotte brievement au-dessus de la barre des taches puis disparait
 * automatiquement SANS laisser la moindre trace dans le centre de notifications.
 */
#ifndef UI_BUBBLE_H
#define UI_BUBBLE_H

#include <windows.h>

#define BUBBLE_WIDTH  340
#define BUBBLE_HEIGHT 74

typedef struct {
    HWND hWnd;
    HINSTANCE hInstance;
    char title[128];
    char message[256];
    int is_error;
    HFONT hFontTitle;
    HFONT hFontText;
    HFONT hFontBadge;
    int isVisible;
} InfoBubble;

/* Initialisation et destruction */
BOOL ui_bubble_init(InfoBubble* bubble, HINSTANCE hInst);
void ui_bubble_cleanup(InfoBubble* bubble);

/* Afficher la bulle discrete (sans polluer le centre de notifications) */
void ui_bubble_show(InfoBubble* bubble, const char* title, const char* message, int is_error, UINT duration_ms);

/* Masquer la bulle */
void ui_bubble_hide(InfoBubble* bubble);

#endif /* UI_BUBBLE_H */
