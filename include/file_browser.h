#ifndef FILE_BROWSER_H
#define FILE_BROWSER_H

#include <stddef.h>

/**
 * @file file_browser.h
 * @brief Navigateur de fichiers pour l'interface interactive
 * @details Modèle de navigation pur, indépendant de ncurses et entièrement
 * testable sans terminal. Gère le répertoire courant, la liste des entrées
 * et l'index de sélection.
 */

/**
 * @brief Taille maximale d'un chemin absolu.
 */
enum
{
  FB_MAX_PATH = 1024,
  /* Nombre maximal d'entrées listées dans un répertoire. */
  FB_MAX_ENTRIES = 512,
  /* Longueur maximale d'un nom d'entrée. */
  FB_NAME_LEN = 256,
};

/**
 * @brief Type d'entrée du navigateur de fichiers.
 */
typedef enum
{
  FB_ENTRY_DIR,  /**< Répertoire. */
  FB_ENTRY_FILE, /**< Fichier. */
} FbEntryType;

/**
 * @brief Une entrée du navigateur de fichiers.
 * @details full_path contient le chemin absolu reconstruit (pour un
 * répertoire : chemin du répertoire, pour un fichier : chemin complet).
 */
typedef struct
{
  FbEntryType type;
  char name[FB_NAME_LEN];
  char full_path[FB_MAX_PATH];
} FbEntry;

/**
 * @brief État du navigateur de fichiers.
 * @details cwd : répertoire courant. entries : liste des entrées.
 * nentries : nombre d'entrées. sel_idx : index de sélection.
 * scroll : défilement interne pour la vue.
 */
typedef struct
{
  char cwd[FB_MAX_PATH];
  FbEntry entries[FB_MAX_ENTRIES];
  int nentries;
  int sel_idx;
  int scroll;
} FileBrowser;

/**
 * @brief Initialise un navigateur vide sur un répertoire de départ.
 * @param browser[in,out] navigateur à initialiser (non NULL).
 * @param start_path[in] chemin de départ (NULL ou invalide => ".").
 * @details Le répertoire n'est pas listé avant fb_open().
 */
void fb_init(FileBrowser* browser, const char* start_path);

/**
 * @brief Liste le contenu d'un répertoire et le définit dans le navigateur.
 * @param browser[in,out] navigateur (non NULL).
 * @param path[in] chemin du répertoire à lister (non NULL).
 * @return 0 en cas de succès, -1 si le répertoire ne peut être ouvert.
 */
int fb_open(FileBrowser* browser, const char* path);

/**
 * @brief Remonte d'un répertoire (..).
 * @param browser[in,out] navigateur (non NULL).
 * @return 0 si le déplacement a eu lieu, -1 sinon (racine atteinte ou erreur).
 */
int fb_go_up(FileBrowser* browser);

/**
 * @brief Déplace la sélection vers le bas d'une ligne (fait suivre le scroll).
 * @param browser[in,out] navigateur (non NULL).
 */
void fb_select_down(FileBrowser* browser);

/**
 * @brief Déplace la sélection vers le haut d'une ligne (fait suivre le scroll).
 * @param browser[in,out] navigateur (non NULL).
 */
void fb_select_up(FileBrowser* browser);

/**
 * @brief Retourne le chemin complet de l'entrée sélectionnée.
 * @param browser[in] navigateur (non NULL).
 * @return chemin complet (non NULL si sélectionné), ou NULL sinon.
 */
const char* fb_selected_path(const FileBrowser* browser);

/**
 * @brief Indique si l'entrée sélectionnée est un répertoire.
 * @param browser[in] navigateur (non NULL).
 * @return 1 si un répertoire est sélectionné, 0 sinon (ou si aucune sélection).
 */
int fb_is_dir_selected(const FileBrowser* browser);

/**
 * @brief Nombre d'entrées listées.
 * @param browser[in] navigateur (non NULL).
 * @return nombre d'entrées (nentries).
 */
int fb_entry_count(const FileBrowser* browser);

/**
 * @brief Pointe sur l'entrée à un index donné.
 * @param browser[in] navigateur (non NULL).
 * @param index[in] index de l'entrée.
 * @return pointeur vers l'entrée, ou NULL si hors bornes.
 */
const FbEntry* fb_entry_at(const FileBrowser* browser, int index);

/**
 * @brief Index de sélection courant.
 * @param browser[in] navigateur (non NULL).
 * @return index de sélection, ou -1 si vide.
 */
int fb_selected_index(const FileBrowser* browser);

/**
 * @brief Ajuste le défilement pour que l'entrée sélectionnée soit visible.
 * @param browser[in,out] navigateur (non NULL).
 * @param window_height[in] hauteur intérieure de la fenêtre d'affichage.
 * @details Appelé par la vue ncurses après chaque déplacement de sélection.
 */
void fb_ensure_visible(FileBrowser* browser, int window_height);

#endif
