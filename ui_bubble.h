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

typedef enum {
    BUBBLE_TYPE_RECEIVE = 0,   /* Vert : Fichier reçu (flèche bas / coche) */
    BUBBLE_TYPE_SEND,          /* Bleu cyan : Fichier envoyé (flèche haut) */
    BUBBLE_TYPE_DELETE,        /* Rouge orangé : Fichier supprimé (croix) */
    BUBBLE_TYPE_RENAME,        /* Violet : Fichier renommé (flèche double) */
    BUBBLE_TYPE_ERROR          /* Rouge : Erreur de synchronisation (!) */
} BubbleType;

typedef struct {
    HWND hWnd;
    HINSTANCE hInstance;
    char title[128];
    char message[256];
    BubbleType type;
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
void ui_bubble_show(InfoBubble* bubble, const char* title, const char* message, BubbleType type, UINT duration_ms);

/* Masquer la bulle */
void ui_bubble_hide(InfoBubble* bubble);

#endif /* UI_BUBBLE_H */
