/**
 * @file file_browser.c
 * @brief Modèle de navigation dans le système de fichiers
 * @details Listre le contenu d'un répertoire, permet de se déplacer (haut/bas,
 * remonter au parent) et de sélectionner un fichier. Indépendant de ncurses :
 * entièrement testable sans terminal. La vue ncurses (draw_file_browser dans
 * ui.c) et le contrôleur (ui_event.c) consomment ce modèle.
 */
#include "file_browser.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

/* Comparateur de tri : répertoires d'abord, puis fichiers, ordre
 * alphabétique insensible à la casse sur le nom. */
static int fb_entry_compare(const void* left_ptr, // NOLINT(bugprone-easily-swappable-parameters)
                            const void* right_ptr)
{
  const FbEntry* entry_a = (const FbEntry*) left_ptr;
  const FbEntry* entry_b = (const FbEntry*) right_ptr;

  if (entry_a->type != entry_b->type)
  {
    /* Les répertoires passent avant les fichiers. */
    return entry_a->type == FB_ENTRY_DIR ? -1 : 1;
  }
  return strcasecmp(entry_a->name, entry_b->name);
}

/* Met à jour le défilement pour que sel_idx soit visible dans une fenêtre
 * de `window_height` lignes. Appelé par la vue après chaque déplacement. */
void fb_ensure_visible(FileBrowser* browser, int window_height)
{
  if (window_height <= 0 || browser->nentries <= 0)
  {
    browser->scroll = 0;
    return;
  }
  if (browser->sel_idx < browser->scroll)
  {
    browser->scroll = browser->sel_idx;
  }
  else if (browser->sel_idx >= browser->scroll + window_height)
  {
    browser->scroll = browser->sel_idx - window_height + 1;
  }
  if (browser->scroll < 0)
  {
    browser->scroll = 0;
  }
  if (browser->scroll > browser->nentries - window_height)
  {
    browser->scroll = browser->nentries > window_height ? browser->nentries - window_height : 0;
  }
}

/* Calcule le chemin parent de `path` dans out (borne à out_size).
 * Retourne 1 si un parent existe, 0 si path est déjà à la racine/relative. */
static int fb_parent_path(const char* path, char* out, size_t out_size)
{
  if (!path || !path[0] || !out || out_size == 0)
  {
    return 0;
  }
  size_t len = strlen(path);
  while (len > 0 && path[len - 1] == '/')
  {
    len--;
  }
  if (len == 0)
  {
    /* Chemin uniquement composé de slashes : la racine est son propre parent. */
    strncpy(out, "/", out_size - 1);
    out[out_size - 1] = '\0';
    return 1;
  }
  /* Trouver le dernier slash (les slashes finaux ont déjà été supprimés). */
  size_t slash = len;
  while (slash > 0 && path[slash - 1] != '/')
  {
    slash--;
  }
  if (slash == 0)
  {
    /* Pas de slash : chemin relatif (ex. "data"). Son parent est ".". */
    strncpy(out, ".", out_size - 1);
    out[out_size - 1] = '\0';
    return 1;
  }
  /* path[slash - 1] est le dernier '/'.
   * Si slash == 1, le chemin est de la forme "x/yyy" et le parent est "x"
   * (soit "/" pour "/yyy", soit "." pour "./yyy", soit "a" pour "a/yyy"). */
  if (slash == 1)
  {
    if (out_size >= 2)
    {
      out[0] = path[0];
      out[1] = '\0';
    }
    else if (out_size == 1)
    {
      out[0] = '\0';
    }
    return 1;
  }
  /* Copier tout ce qui précède le dernier slash. */
  strncpy(out, path, slash - 1);
  out[slash - 1] = '\0';
  return 1;
}

/* Construit le chemin complet parent/child dans out (borne à FB_MAX_PATH).
 * Retourne 0 en cas de succès, -1 si le résultat est tronqué. */
static int fb_join_path(char* out, size_t out_size, const char* parent, const char* child)
{
  int written = snprintf(out, out_size, "%s/%s", parent, child);
  if (written < 0 || (size_t) written >= out_size)
  {
    return -1;
  }
  return 0;
}

/* Liste le répertoire path dans browser (entries + nentries). Trie les entrées.
 * Retourne 0 en cas de succès, -1 sinon. */
static int fb_list_dir(FileBrowser* browser, const char* path)
{
  /* Copier path dans un buffer local : path peut pointer vers
   * browser->entries[sel_idx].full_path (passe depuis ui.c via
   * fb_open(&browser, entry->full_path)). Les ecritures dans
   * browser->entries[count].full_path pendant la boucle corrompraient
   * sinon path lui-meme. */
  char path_buf[FB_MAX_PATH];
  strncpy(path_buf, path, FB_MAX_PATH - 1);
  path_buf[FB_MAX_PATH - 1] = '\0';

  DIR* dir = opendir(path_buf);
  if (!dir)
  {
    return -1;
  }

  int count = 0;
  const struct dirent* dir_entry;
  while ((dir_entry = readdir(dir)) != NULL && count < FB_MAX_ENTRIES)
  {
    /* Ignore "." (le repertoire courant ne figure pas dans la liste),
     * mais ".." est liste pour permettre la remonte au parent. */
    if (dir_entry->d_name[0] == '.' && dir_entry->d_name[1] == '\0')
    {
      continue;
    }

    FbEntry* entry = &browser->entries[count];
    memset(entry, 0, sizeof(*entry));

    if (dir_entry->d_name[0] == '.' && dir_entry->d_name[1] == '.' && dir_entry->d_name[2] == '\0')
    {
      /* Entree ".." : repertoire parent. */
      strncpy(entry->name, "..", FB_NAME_LEN - 1);
      entry->name[FB_NAME_LEN - 1] = '\0';
      entry->type = FB_ENTRY_DIR;
      char parent[FB_MAX_PATH];
      if (fb_parent_path(path_buf, parent, sizeof(parent)))
      {
        strncpy(entry->full_path, parent, FB_MAX_PATH - 1);
      }
      else
      {
        strncpy(entry->full_path, path_buf, FB_MAX_PATH - 1);
      }
      entry->full_path[FB_MAX_PATH - 1] = '\0';
    }
    else
    {
      strncpy(entry->name, dir_entry->d_name, FB_NAME_LEN - 1);
      entry->name[FB_NAME_LEN - 1] = '\0';

      /* Détermine le type via lstat (ne suit pas les liens symboliques). */
      char full[FB_MAX_PATH];
      if (fb_join_path(full, sizeof(full), path_buf, dir_entry->d_name) != 0)
      {
        closedir(dir);
        return -1;
      }
      struct stat stat_buf;
      if (lstat(full, &stat_buf) != 0)
      {
        /* Si lstat échoue, on considère comme un fichier (le chargement
         * échouera proprement plus tard si besoin). */
        entry->type = FB_ENTRY_FILE;
      }
      else
      {
        entry->type = S_ISDIR(stat_buf.st_mode) ? FB_ENTRY_DIR : FB_ENTRY_FILE;
      }
      strncpy(entry->full_path, full, FB_MAX_PATH - 1);
      entry->full_path[FB_MAX_PATH - 1] = '\0';
    }

    count++;
  }
  closedir(dir);

  browser->nentries = count;
  if (count > 0)
  {
    qsort(browser->entries, (size_t) count, sizeof(FbEntry), fb_entry_compare);
    browser->sel_idx = 0;
    browser->scroll = 0;
  }
  else
  {
    browser->sel_idx = -1;
    browser->scroll = 0;
  }
  return 0;
}

void fb_init(FileBrowser* browser, const char* start_path)
{
  if (!browser)
  {
    return;
  }
  memset(browser, 0, sizeof(*browser));
  browser->sel_idx = -1;
  if (start_path && start_path[0] != '\0')
  {
    strncpy(browser->cwd, start_path, FB_MAX_PATH - 1);
    browser->cwd[FB_MAX_PATH - 1] = '\0';
  }
  else
  {
    strncpy(browser->cwd, ".", FB_MAX_PATH - 1);
    browser->cwd[FB_MAX_PATH - 1] = '\0';
  }
}

int fb_open(FileBrowser* browser, const char* path)
{
  if (!browser || !path || path[0] == '\0')
  {
    return -1;
  }
  struct stat stat_buf;
  if (stat(path, &stat_buf) != 0 || !S_ISDIR(stat_buf.st_mode))
  {
    return -1;
  }
  strncpy(browser->cwd, path, FB_MAX_PATH - 1);
  browser->cwd[FB_MAX_PATH - 1] = '\0';
  return fb_list_dir(browser, path);
}

int fb_go_up(FileBrowser* browser)
{
  if (!browser || browser->cwd[0] == '\0')
  {
    return -1;
  }
  /* Recherche le dernier '/' pour remonter. Si aucun, on est à la racine
   * relative (.). Rien à faire. */
  size_t len = strlen(browser->cwd);
  while (len > 0 && browser->cwd[len - 1] == '/')
  {
    len--;
  }
  size_t slash = len;
  while (slash > 0 && browser->cwd[slash - 1] != '/')
  {
    slash--;
  }
  if (slash == 0)
  {
    /* Pas de '/' : déjà à la racine relative. */
    return -1;
  }
  char parent[FB_MAX_PATH];
  size_t parent_len = slash;
  memcpy(parent, browser->cwd, parent_len);
  parent[parent_len] = '\0';
  /* Retirer le slash final (sauf racine "/"). */
  if (parent_len > 1 && parent[parent_len - 1] == '/')
  {
    parent[--parent_len] = '\0';
  }
  if (parent[0] == '\0')
  {
    strncpy(parent, "/", sizeof(parent) - 1);
  }
  parent[sizeof(parent) - 1] = '\0';
  strncpy(browser->cwd, parent, FB_MAX_PATH - 1);
  browser->cwd[FB_MAX_PATH - 1] = '\0';
  return fb_list_dir(browser, parent);
}

void fb_select_down(FileBrowser* browser)
{
  if (!browser || browser->nentries <= 0)
  {
    return;
  }
  if (browser->sel_idx < 0)
  {
    browser->sel_idx = 0;
  }
  else if (browser->sel_idx + 1 < browser->nentries)
  {
    browser->sel_idx++;
  }
}

void fb_select_up(FileBrowser* browser)
{
  if (!browser || browser->nentries <= 0)
  {
    return;
  }
  if (browser->sel_idx <= 0)
  {
    browser->sel_idx = 0;
  }
  else
  {
    browser->sel_idx--;
  }
}

const char* fb_selected_path(const FileBrowser* browser)
{
  if (!browser || browser->sel_idx < 0 || browser->sel_idx >= browser->nentries)
  {
    return NULL;
  }
  return browser->entries[browser->sel_idx].full_path;
}

int fb_is_dir_selected(const FileBrowser* browser)
{
  if (!browser || browser->sel_idx < 0 || browser->sel_idx >= browser->nentries)
  {
    return 0;
  }
  return browser->entries[browser->sel_idx].type == FB_ENTRY_DIR ? 1 : 0;
}

int fb_entry_count(const FileBrowser* browser)
{
  if (!browser)
  {
    return 0;
  }
  return browser->nentries;
}

const FbEntry* fb_entry_at(const FileBrowser* browser, int index)
{
  if (!browser || index < 0 || index >= browser->nentries)
  {
    return NULL;
  }
  return &browser->entries[index];
}

int fb_selected_index(const FileBrowser* browser)
{
  if (!browser)
  {
    return -1;
  }
  return browser->sel_idx;
}
