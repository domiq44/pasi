/**
 * @file ui.h
 * @brief Interface de dessin ncurses pour l'interpréteur de pseudo-code
 * @details Centralise toutes les fonctions d'affichage : code, variables, résultats,
 * barre de statut, écran d'aide.
 */
#ifndef UI_H
#define UI_H

#include "../include/app.h"
#include "../include/config.h"
#include <ncurses.h>
#include <stdbool.h>

typedef enum
{
  FOCUS_CODE = 0,
  FOCUS_VARS = 1,
  FOCUS_RESULTS = 2,
} FocusPanel;

/* Etat d'un panneau UI (scroll + selection), local a la boucle
 * d'evenements (src/ui_event.c) : le coeur (App) ne connait ni le focus
 * ni la pause/la vitesse, qui sont des notions d'affichage. */
typedef struct
{
  int scroll;
  int sel_start;
  int sel_end;
  int selecting;
} PanelState;

void panel_reset(PanelState* panel);
void panel_clear_selection(PanelState* panel);
/* Etend la selection vers le haut/bas en suivant le scroll si besoin ;
 * max_items borne les indices, window_height est la hauteur interieure. */
void panel_extend_up(PanelState* panel, int max_items, int window_height);
void panel_extend_down(PanelState* panel, int max_items, int window_height);
/* Nombre de lignes affichees dans App.results (0 si vide). */
int ui_count_result_lines(const char* results);
/* Points d'arret : tableau de flags indexe par ligne source (1..max_line),
 * local a la boucle d'evenements comme PanelState (jamais dans App).
 * Toggle retourne le nouvel etat (1 pose, 0 retire, -1 ligne invalide). */
int ui_breakpoint_toggle(unsigned char* breakpoints, int max_line, int src_line);
int ui_breakpoint_at(const unsigned char* breakpoints, int max_line, int src_line);
int ui_breakpoint_count(const unsigned char* breakpoints, int max_line);
/* Efface tous les points d'arret du tableau (borne 1..max_line). */
void ui_breakpoint_clear_all(unsigned char* breakpoints, int max_line);
/* Arret auto sur point d'arret : vrai si src_line est marquee et si ce
 * parking (park_seq) n'a pas deja ete consomme par un arret precedent,
 * pour que la reprise depuis l'arret meme ne redeclenche pas en boucle. */
int ui_breakpoint_should_pause(const unsigned char* breakpoints, int max_line, int src_line,
                               int park_seq, int hit_seq);
/* Pas par-dessus : vrai quand l'execution est revenue au niveau de frames
 * vise au depart du pas (ou terminee) ; appele seulement worker gare. */
int ui_step_over_should_stop(int target_frames, int current_frames, int done);

/* Initialise ncurses et les couleurs depuis la configuration. Retourne 0 en
 * cas de succès, -1 si ncurses ne peut pas être initialisé. */
int ui_init(const Config* cfg);

/* Boucle d'événements de l'interface interactive (touches, dessin, exécution
 * pas à pas / auto). Bloque jusqu'à ce que l'utilisateur quitte. */
void ui_run(App* app, Config* cfg);

/* Charge un nouveau fichier de pseudo-code depuis l'interface (saisie de
 * chemin via une fenetre modale, chargement puis reset de l'execution).
 * Retourne 0 en cas de succes, -1 sinon. L'utilisateur reste dans
 * l'interface apres l'operation. */
int ui_prompt_load(App* app);

/* Ouvre un navigateur de fichiers ncurses (modale centree) permettant a
 * l'utilisateur de parcourir l'arborescence et de choisir un fichier.
 * Le navigateur demarre dans le dernier répertoire explore (config last_dir).
 * Le chemin du fichier selectionne est copie dans out_path (borne à
 * out_size). Retourne 0 si un fichier est selectionne, -1 si annulation.
 * Independante de App : seule la saisie du chemin est gérée ici. */
int ui_browse_file(const Config* cfg, char* out_path, size_t out_size);

/* Nettoie ncurses (endwin). À appeler après ui_run. */
void ui_cleanup(void);

void draw_code(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end,
               const unsigned char* breakpoints);
/* Categorie de coloration d'un token du code source : 0 variable,
 * 1 mot-cle, 2 type, 3 booleen, 4 builtin. Comparaison insensible a la
 * casse, accents É/À inclus (les mots-cles des routines et
 * enregistrements sont colores comme mots-cles).
 * NULL ou chaine vide donnent 0. Testable sans ncurses. */
int ui_highlight_token(const char* ident);
void draw_vars(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end,
               int wrap);
void draw_results(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                  int sel_end, int wrap);
void draw_status(WINDOW* win, App* app, int speed_ms, int cols, FocusPanel focus, int bp_count);
void draw_help(WINDOW* parent, int cols, int rows, const Config* cfg);

#endif
