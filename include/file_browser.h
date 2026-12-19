#ifndef FILE_BROWSER_H
#define FILE_BROWSER_H

#include <stddef.h>

/* Taille maximale d'un chemin absolu. */
enum
{
  FB_MAX_PATH = 1024,
  /* Nombre maximal d'entrées listées dans un répertoire. */
  FB_MAX_ENTRIES = 512,
  /* Longueur maximale d'un nom d'entrée. */
  FB_NAME_LEN = 256,
};

typedef enum
{
  FB_ENTRY_DIR,
  FB_ENTRY_FILE,
} FbEntryType;

/* Une entrée du navigateur de fichiers. */
typedef struct
{
  FbEntryType type;
  char name[FB_NAME_LEN];
  /* Chemin absolu reconstruit (pour un répertoire : chemin du répertoire,
   * pour un fichier : chemin complet du fichier). */
  char full_path[FB_MAX_PATH];
} FbEntry;

/* État du navigateur de fichiers : répertoire courant, liste des entrées,
 * index de sélection et défilement. Ce module est indépendant de ncurses et
 * entièrement testable sans terminal (SRP : modèle de navigation pur). */
typedef struct
{
  char cwd[FB_MAX_PATH];
  FbEntry entries[FB_MAX_ENTRIES];
  int nentries;
  int sel_idx;
  int scroll;
} FileBrowser;

/* Initialise un navigateur vide sur le répertoire start_path (ou "." si NULL
 * ou chemin invalide). Le répertoire n'est pas listé avant fb_open(). */
void fb_init(FileBrowser* browser, const char* start_path);

/* Liste le contenu du répertoire path et en définit le contenu du navigateur.
 * Retourne 0 en cas de succès, -1 si le répertoire ne peut être ouvert. */
int fb_open(FileBrowser* browser, const char* path);

/* Remonte d'un répertoire (..). Retourne 0 si le déplacement a eu lieu,
 * -1 sinon (racine atteinte ou erreur). */
int fb_go_up(FileBrowser* browser);

/* Déplace la sélection vers le bas d'une ligne (fait suivre le scroll). */
void fb_select_down(FileBrowser* browser);

/* Déplace la sélection vers le haut d'une ligne (fait suivre le scroll). */
void fb_select_up(FileBrowser* browser);

/* Retourne le chemin complet de l'entrée actuellement sélectionnée, ou NULL
 * si aucune entrée n'est sélectionnée. */
const char* fb_selected_path(const FileBrowser* browser);

/* Retourne 1 si l'entrée sélectionnée est un répertoire, 0 sinon (ou si
 * aucune sélection). */
int fb_is_dir_selected(const FileBrowser* browser);

/* Nombre d'entrées listées. */
int fb_entry_count(const FileBrowser* browser);

/* Pointe sur l'entrée à l'index idx, ou NULL si hors bornes. */
const FbEntry* fb_entry_at(const FileBrowser* browser, int index);

/* Index de sélection courant (ou -1 si vide). */
int fb_selected_index(const FileBrowser* browser);

/* Ajuste le défilement interne pour que l'entrée sélectionnée soit visible
 * dans une fenêtre de `window_height` lignes. Appelé par la vue ncurses après
 * chaque déplacement de sélection. */
void fb_ensure_visible(FileBrowser* browser, int window_height);

#endif
