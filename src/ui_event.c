/**
 * @file ui_event.c
 * @brief Boucle d'evenements et controleur de l'interface ncurses
 * @details Initialisation, nettoyage, boucle principale (touches, scroll,
 * selection, auto-execution) et saisie de fichier depuis l'interface.
 */
#include "../include/ui.h"
#include "../include/exec_control.h"
#include "../include/app.h"
#include "../include/config.h"
#include "../include/log.h"
#include "../include/vm.h"
#include "../include/resize.h"
#include "../include/clipboard.h"
#include "../include/file.h"
#include "../include/file_browser.h"
#include <ncurses.h>
#include <ctype.h>
#include <string.h>
#include <time.h>

/* ---------- Initialisation / nettoyage ncurses ---------- */

int ui_init(const Config* cfg)
{
  initscr();
  if (!stdscr)
  {
    return -1;
  }
  cbreak();
  noecho();
  keypad(stdscr, TRUE);
  curs_set(0);
  scrollok(stdscr, FALSE); /* empecher le scroll automatique de l'ecran principal */

  if (has_colors())
  {
    start_color();
    /* UI colors */
    init_pair(1, (short) cfg->code_fg, (short) cfg->code_bg);
    init_pair(2, (short) cfg->var_fg, (short) cfg->var_bg);
    init_pair(3, (short) cfg->result_fg, (short) cfg->result_bg);
    init_pair(4, (short) cfg->status_fg, (short) cfg->status_bg);
    /* Syntax highlighting colors */
    init_pair(5, (short) cfg->kw_fg, (short) cfg->kw_bg);            /* Keywords */
    init_pair(6, (short) cfg->type_fg, (short) cfg->type_bg);        /* Types */
    init_pair(7, (short) cfg->str_fg, (short) cfg->str_bg);          /* Strings */
    init_pair(8, (short) cfg->num_fg, (short) cfg->num_bg);          /* Numbers */
    init_pair(9, (short) cfg->op_fg, (short) cfg->op_bg);            /* Operators */
    init_pair(10, (short) cfg->var_fg2, (short) cfg->var_bg2);       /* Variables */
    init_pair(11, (short) cfg->bool_fg, (short) cfg->bool_bg);       /* Booleans */
    init_pair(12, (short) cfg->builtin_fg, (short) cfg->builtin_bg); /* Builtins */
    init_pair(13, (short) cfg->comment_fg, (short) cfg->comment_bg); /* Comments */
  }
  return 0;
}

void ui_cleanup(void)
{
  endwin();
}

/* ---------- Chargement d'un fichier depuis l'UI ---------- */

int ui_prompt_load(App* app)
{
  /* Fenetre modale centree pour la saisie du nom de fichier.
   * Elle n'utilise jamais la derniere ligne du terminal, donc aucun scroll. */
  int form_rows;
  int form_cols;
  getmaxyx(stdscr, form_rows, form_cols);

  const char* form_title = " Charger un fichier ";
  const char* form_prompt = "Fichier (Echap ou Entree vide pour annuler):";
  int form_h = 6;
  int form_w = (int) strlen(form_prompt) + 12; /* texte + marge gauche/droite + saisie */
  if (form_w < 50)
  {
    form_w = 50;
  }
  /* Borner au terminal : newwin() avec une taille/debordement invalide
   * retournerait NULL (deja gere) mais perdrait la modale silencieusement. */
  if (form_w > form_cols)
  {
    form_w = form_cols;
  }
  if (form_h > form_rows)
  {
    form_h = form_rows;
  }
  int form_y = (form_rows - form_h) / 2;
  int form_x = (form_cols - form_w) / 2;
  if (form_y < 0)
  {
    form_y = 0;
  }
  if (form_x < 0)
  {
    form_x = 0;
  }
  WINDOW* form = newwin(form_h, form_w, form_y, form_x);
  if (!form)
  {
    return -1;
  }
  scrollok(form, FALSE);
  keypad(form, TRUE);

  wbkgd(form, COLOR_PAIR(4));
  box(form, 0, 0);
  mvwprintw(form, 1, (form_w - (int) strlen(form_title)) / 2, "%s", form_title);
  mvwprintw(form, 3, 2, "%s", form_prompt);
  wrefresh(form);

  curs_set(1);
  char buf[512];
  int len = 0;
  buf[0] = '\0';

  /* Espace disponible pour la saisie : largeur de la fenetre moins les deux bordures */
  int max_input_len = form_w - 4;
  if (max_input_len < 1)
  {
    max_input_len = 1;
  }

  nodelay(form, FALSE);
  while (1)
  {
    mvwprintw(form, 4, 2, "%s", buf);
    wclrtoeol(form);
    /* Restaurer le bord droit efface par wclrtoeol */
    mvwaddch(form, 4, form_w - 1, ACS_VLINE);
    wmove(form, 4, 2 + len);
    wrefresh(form);

    int input_key = wgetch(form);
    if (input_key == 27) /* Echap: annuler */
    {
      curs_set(0);
      delwin(form);
      return -1;
    }
    if (input_key == 10 || input_key == 13) /* Entree: valider (vide = annuler) */
    {
      break;
    }
    if (input_key == 127 || input_key == 8) /* Backspace */
    {
      if (len > 0)
      {
        len--;
        buf[len] = '\0';
      }
      continue;
    }
    if (input_key >= 32 && input_key < 127 && len < max_input_len) /* imprimable */
    {
      buf[len++] = (char) input_key;
      buf[len] = '\0';
    }
  }

  curs_set(0);
  delwin(form);

  if (buf[0] == '\0')
  {
    /* Saisie vide: garder le fichier precedent */
    return -1;
  }

  if (file_load(buf, app) != 0)
  {
    /* Message d'erreur dans une petite fenetre modale centree */
    int err_h = 4;
    int err_w = (int) strlen(buf) + 40;
    if (err_w > form_cols - 4)
    {
      err_w = form_cols - 4;
    }
    if (err_w < 40)
    {
      err_w = 40;
    }
    if (err_w > form_cols)
    {
      err_w = form_cols;
    }
    if (err_h > form_rows)
    {
      err_h = form_rows;
    }
    int err_y = (form_rows - err_h) / 2;
    int err_x = (form_cols - err_w) / 2;
    if (err_y < 0)
    {
      err_y = 0;
    }
    if (err_x < 0)
    {
      err_x = 0;
    }
    WINDOW* err = newwin(err_h, err_w, err_y, err_x);
    if (err)
    {
      wbkgd(err, COLOR_PAIR(4));
      box(err, 0, 0);
      mvwprintw(err, 1, (err_w - 22) / 2, " Erreur de chargement ");
      mvwprintw(err, 2, 2, "Impossible de charger: %s", buf);
      mvwprintw(err, 3, 2, "Appuyez sur une touche pour continuer.");
      wrefresh(err);
      (void) wgetch(err);
      delwin(err);
      /* Redessiner l ecran principal pour effacer toute trace de la fenetre derreur */
      touchwin(stdscr);
      wrefresh(stdscr);
    }
    return -1;
  }

  reset_exec(app);
  return 0;
}

/* ---------- Boucle d'evenements UI ---------- */

void panel_reset(PanelState* panel)
{
  if (!panel)
  {
    return;
  }
  panel->scroll = 0;
  panel_clear_selection(panel);
}

void panel_clear_selection(PanelState* panel)
{
  if (!panel)
  {
    return;
  }
  panel->sel_start = -1;
  panel->sel_end = -1;
  panel->selecting = 0;
}

void panel_extend_up(PanelState* panel,
                     int max_items, // NOLINT(bugprone-easily-swappable-parameters)
                     int window_height)
{
  if (!panel || window_height <= 0)
  {
    return;
  }
  if (!panel->selecting)
  {
    panel->sel_start = panel->scroll + (window_height / 2);
    panel->sel_end = panel->sel_start;
    panel->selecting = 1;
  }
  if (panel->sel_end > 0)
  {
    panel->sel_end--;
  }
  if (panel->sel_end < panel->scroll)
  {
    panel->scroll = panel->sel_end;
  }
  (void) max_items; /* la borne basse est 0, independante du nombre d'items */
}

void panel_extend_down(PanelState* panel,
                       int max_items, // NOLINT(bugprone-easily-swappable-parameters)
                       int window_height)
{
  if (!panel || window_height <= 0)
  {
    return;
  }
  if (!panel->selecting)
  {
    panel->sel_start = panel->scroll + (window_height / 2);
    panel->sel_end = panel->sel_start;
    panel->selecting = 1;
  }
  if (panel->sel_end + 1 < max_items)
  {
    panel->sel_end++;
  }
  if (panel->sel_end >= panel->scroll + window_height)
  {
    panel->scroll = panel->sel_end - window_height + 1;
  }
}

int ui_count_result_lines(const char* results)
{
  if (!results || !results[0])
  {
    return 0;
  }
  int lines = 0;
  for (const char* ptr = results; *ptr; ptr++)
  {
    if (*ptr == '\n')
    {
      lines++;
    }
  }
  size_t len = strlen(results);
  if (results[len - 1] != '\n')
  {
    lines++;
  }
  return lines;
}

/* ---------- Points d'arret et pas par-dessus (predicats purs, testes) ---------- */

int ui_breakpoint_at(const unsigned char* breakpoints, int max_line, int src_line)
{
  if (!breakpoints || src_line < 1 || src_line > max_line)
  {
    return 0;
  }
  return breakpoints[src_line] ? 1 : 0;
}

int ui_breakpoint_toggle(unsigned char* breakpoints, int max_line, int src_line)
{
  if (!breakpoints || src_line < 1 || src_line > max_line)
  {
    return -1;
  }
  breakpoints[src_line] = breakpoints[src_line] ? 0 : 1;
  return breakpoints[src_line] ? 1 : 0;
}

int ui_breakpoint_count(const unsigned char* breakpoints, int max_line)
{
  if (!breakpoints || max_line < 1)
  {
    return 0;
  }
  int count = 0;
  for (int line = 1; line <= max_line; line++)
  {
    if (breakpoints[line])
    {
      count++;
    }
  }
  return count;
}

/* Efface tous les points d'arret. */
void ui_breakpoint_clear_all(unsigned char* breakpoints, int max_line)
{
  if (!breakpoints || max_line < 1)
  {
    return;
  }
  for (int line = 1; line <= max_line; line++)
  {
    breakpoints[line] = 0;
  }
}

int ui_breakpoint_should_pause(const unsigned char* breakpoints, int max_line,
                               int src_line, // NOLINT(bugprone-easily-swappable-parameters)
                               int park_seq, // NOLINT(bugprone-easily-swappable-parameters)
                               int hit_seq)
{
  if (park_seq == hit_seq)
  {
    return 0; /* ce parking a deja decline un arret : la reprise le consomme */
  }
  return ui_breakpoint_at(breakpoints, max_line, src_line);
}

int ui_step_over_should_stop(int target_frames, int current_frames, int done)
{
  return done || current_frames <= target_frames;
}

/* Ligne source du pc courant (meme repli que draw_code quand src_line est
 * absent) ; a n'appeler que worker gare, App est alors stable. */
static int ui_current_src_line(const App* app)
{
  if (!app || app->pc < 0 || app->pc >= app->nstmts)
  {
    return 0;
  }
  int line = app->stmts[app->pc].src_line;
  return line > 0 ? line : app->pc + 1;
}

/* Renvoie la ligne source du statement selectionne dans le panneau Code
 * (sel_start si selection active, sinon 0). A n'appeler que worker gare. */
static int ui_selected_code_src_line(const App* app, const PanelState* panel)
{
  if (!app || !panel || panel->sel_start < 0 || panel->sel_start >= app->nstmts)
  {
    return 0;
  }
  int line = app->stmts[panel->sel_start].src_line;
  return line > 0 ? line : panel->sel_start + 1;
}

/* Hauteur interieure (hors bordures) d'une fenetre, bornee a >= 0 : sur un
 * terminal minuscule getmaxy() peut valoir 1 ou 2, et les anciens calculs
 * (getmaxy - 2) partaient alors en negatif dans les comparaisons. */
static int panel_window_height(WINDOW* win)
{
  if (!win)
  {
    return 0;
  }
  int height = getmaxy(win) - 2;
  return height > 0 ? height : 0;
}

static PanelState* panel_for_focus(PanelState panels[3], FocusPanel focus)
{
  return &panels[focus];
}

static int panel_max_items(const App* app, FocusPanel focus)
{
  switch (focus)
  {
  case FOCUS_CODE:
    return app->nstmts;
  case FOCUS_VARS:
    return app->nvars;
  case FOCUS_RESULTS:
    return ui_count_result_lines(app->results);
  }
  return 0;
}

static WINDOW* panel_window_for_focus(WINDOW* const wins[3], FocusPanel focus)
{
  return wins[focus];
}

/* Lecteur de saisie Lire injecte dans App.read_line : toute la partie
 * ncurses (echo, curseur, prompt sur la derniere ligne, getnstr) vit ici,
 * cote UI ; le coeur src/vm.c ne depend plus de ncurses. Retourne 1 si une
 * ligne a ete saisie, 0 si getnstr echoue (EOF/fermeture). */
static int ui_read_line(void* ctx, const char* var_name, char* buf, int buf_size)
{
  (void) ctx;
  int rows = getmaxy(stdscr);
  echo();
  curs_set(1);
  mvprintw(rows > 0 ? rows - 1 : 0, 0, "Input %s: ", var_name);
  clrtoeol();
  int read_ok = getnstr(buf, buf_size) == OK;
  noecho();
  curs_set(0);
  return read_ok;
}

static long long exec_now_ms(void)
{
  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  return ((long long) now.tv_sec * 1000) + (now.tv_nsec / 1000000);
}

void ui_run(App* app, Config* cfg)
{
  int rows;
  int cols;
  getmaxyx(stdscr, rows, cols);
  if (rows < 3)
  {
    rows = 3;
  }
  if (cols < 3)
  {
    cols = 3;
  }
  int leftw = cols * 2 / 3;
  if (leftw < 1)
  {
    leftw = 1;
  }
  if (leftw > cols - 1)
  {
    leftw = cols - 1;
  }
  int rtoph = rows / 2;
  if (rtoph < 1)
  {
    rtoph = 1;
  }
  if (rtoph > rows - 2)
  {
    rtoph = rows - 2;
  }
  WINDOW* wins[3];
  wins[FOCUS_CODE] = newwin(rows - 1, leftw, 0, 0);
  wins[FOCUS_VARS] = newwin(rtoph, cols - leftw, 0, leftw);
  wins[FOCUS_RESULTS] = newwin(rows - 1 - rtoph, cols - leftw, rtoph, leftw);
  WINDOW* wstatus = newwin(1, cols, rows - 1, 0);
  if (!wins[FOCUS_CODE] || !wins[FOCUS_VARS] || !wins[FOCUS_RESULTS] || !wstatus)
  {
    /* Terminal trop petit pour les fenetres : ne pas dereferencer NULL. */
    for (int idx = 0; idx < 3; idx++)
    {
      if (wins[idx])
      {
        delwin(wins[idx]);
      }
    }
    if (wstatus)
    {
      delwin(wstatus);
    }
    return;
  }
  WINDOW* wcode = wins[FOCUS_CODE];
  WINDOW* wvar = wins[FOCUS_VARS];
  WINDOW* wres = wins[FOCUS_RESULTS];
  PanelState panels[3] = {{0, -1, -1, 0}, {0, -1, -1, 0}, {0, -1, -1, 0}};
  /* Pause et vitesse : etat d'affichage local a cette boucle, pas du
   * coeur (l'ancien App.paused/speed_ms obligeait app.h a connaitre l'UI). */
  int paused = 0;
  int wrap_lines = 0;
  int speed_ms = 300;
  int auto_run = 0;
  /* Points d'arret par ligne source et pas par-dessus en cours : etat local
   * a la boucle comme paused/wrap_lines, jamais dans App. step_over_frames
   * est le niveau de frames vise (-1 = inactif) ; bp_hit_seq memorise le
   * parking qui a decline le dernier arret pour ne pas le redeclencher. */
  unsigned char breakpoints[MAX_LINES + 2];
  memset(breakpoints, 0, sizeof(breakpoints));
  int bp_hit_seq = -1;
  int step_over_frames = -1;
  FocusPanel focus = FOCUS_CODE;
  /* Si l'utilisateur a scrolle manuellement le panneau Code, on ne le
   * recadre pas automatiquement sur le PC au retour du focus. */
  int code_scroll_manual = 0;
  ExecControl* ctl = exec_control_create(app);
  reset_exec(app);
  exec_control_start(ctl);
  long long last_grant_ms = 0;
  int key;
  while (1)
  {
    PanelState* panel = panel_for_focus(panels, focus);
    WINDOW* focus_win = panel_window_for_focus(wins, focus);
    int focus_height = panel_window_height(focus_win);
    /* Saisie Lire en attente : le prompt ncurses se fait ici, sur le
     * thread UI ; le worker gardera le brouillon jusqu'a la reponse. */
    char input_name[128];
    if (exec_control_take_input_request(ctl, input_name, sizeof(input_name)))
    {
      char line_buf[MAX_STR];
      int input_ok = ui_read_line(NULL, input_name, line_buf, (int) sizeof(line_buf) - 1);
      exec_control_provide_input(ctl, line_buf, input_ok);
    }
    /* Dessin seulement worker gare : App est alors stable. */
    if (exec_control_is_parked(ctl))
    {
      draw_code(wcode, app, panels[FOCUS_CODE].scroll, focus == FOCUS_CODE,
                panels[FOCUS_CODE].sel_start, panels[FOCUS_CODE].sel_end, breakpoints);
      draw_vars(wvar, app, panels[FOCUS_VARS].scroll, focus == FOCUS_VARS,
                panels[FOCUS_VARS].sel_start, panels[FOCUS_VARS].sel_end, wrap_lines);
      draw_results(wres, app, panels[FOCUS_RESULTS].scroll, focus == FOCUS_RESULTS,
                   panels[FOCUS_RESULTS].sel_start, panels[FOCUS_RESULTS].sel_end, wrap_lines);
      draw_status(wstatus, app, speed_ms, cols, focus, ui_breakpoint_count(breakpoints, MAX_LINES));
      wrefresh(wstatus);
    }
    /* Distribution des jetons, seulement worker gare pour lire App.
     * Pas par-dessus : enchaine les jetons sans cadence jusqu'au retour au
     * niveau de frames vise (un point d'arret rencontre en cours annule le
     * pas et met en pause). Auto-run : cadence speed_ms, avec arret sur
     * point d'arret de la ligne ou le worker vient de se garer. */
    if (step_over_frames >= 0 && exec_control_is_done(ctl))
    {
      step_over_frames = -1;
    }
    else if (step_over_frames >= 0 && exec_control_is_parked(ctl))
    {
      int seq = exec_control_park_seq(ctl);
      int line = ui_current_src_line(app);
      if (ui_breakpoint_should_pause(breakpoints, MAX_LINES, line, seq, bp_hit_seq))
      {
        bp_hit_seq = seq;
        paused = 1;
        step_over_frames = -1;
      }
      else if (ui_step_over_should_stop(step_over_frames, app->nframes, 0))
      {
        step_over_frames = -1; /* atterri sur l'instruction suivante */
      }
      else
      {
        exec_control_grant_step(ctl);
      }
    }
    else if (auto_run && !paused && !exec_control_is_done(ctl))
    {
      long long now_ms = exec_now_ms();
      if (exec_control_is_parked(ctl) && now_ms - last_grant_ms >= speed_ms)
      {
        int seq = exec_control_park_seq(ctl);
        int line = ui_current_src_line(app);
        if (ui_breakpoint_should_pause(breakpoints, MAX_LINES, line, seq, bp_hit_seq))
        {
          bp_hit_seq = seq;
          paused = 1;
        }
        else
        {
          exec_control_grant_step(ctl);
          last_grant_ms = now_ms;
        }
      }
    }
    nodelay(stdscr, TRUE);
    key = getch();
    nodelay(stdscr, FALSE);
    if (key == ERR)
    {
      /* Repos : napms au lieu d'une boucle occupee a 100 % de CPU
       * (redessin + getch en continu entre deux touches). En auto-run,
       * un pas plus court cadence la distribution des jetons. */
      napms(auto_run && !paused ? 10 : 50);
      continue;
    }
    /* Focus switching: Tab/Shift-Tab or Ctrl+Tab */
    if (key == '\t' || key == KEY_BTAB || key == 9 || key == 353)
    {
      FocusPanel prev_focus = focus;
      if (key == KEY_BTAB || key == 353) /* Shift-Tab */
      {
        focus = (FocusPanel) ((focus + 2) % 3);
      }
      else
      {
        focus = (FocusPanel) ((focus + 1) % 3);
      }
      for (int idx = 0; idx < 3; idx++)
      {
        panel_clear_selection(&panels[idx]);
      }
      /* Retour au panneau Code : recentrer sur le PC si l'utilisateur n'a
       * pas scrolle manuellement. */
      if (focus == FOCUS_CODE && prev_focus != FOCUS_CODE && !code_scroll_manual)
      {
        int pc_val = app->pc;
        if (pc_val >= 0 && pc_val < app->nstmts)
        {
          panels[FOCUS_CODE].scroll = pc_val > (focus_height / 2) ? pc_val - (focus_height / 2) : 0;
          int max_items = panel_max_items(app, FOCUS_CODE);
          if (panels[FOCUS_CODE].scroll > max_items - focus_height)
          {
            panels[FOCUS_CODE].scroll = max_items > focus_height ? max_items - focus_height : 0;
          }
        }
      }
      continue;
    }
    /* max_items est toujours disponible pour permettre le scroll/selection
     * meme en auto-run (pour poser des breakpoints futurs). */
    int max_items = panel_max_items(app, focus);
    if (key == KEY_UP)
    {
      if (panel->scroll > 0)
      {
        panel->scroll--;
      }
      if (focus == FOCUS_CODE)
      {
        code_scroll_manual = 1;
      }
      if (panel->sel_start < 0)
      {
        panel->sel_start = panel->scroll;
        panel->sel_end = panel->scroll;
      }
      else
      {
        int new_start = panel->sel_start - 1;
        if (new_start < 0)
        {
          new_start = 0;
        }
        if (new_start < panel->scroll)
        {
          panel->scroll = new_start;
        }
        panel->sel_start = new_start;
        panel->sel_end = new_start;
      }
      continue;
    }
    if (key == KEY_DOWN)
    {
      if (panel->scroll + focus_height <= max_items)
      {
        panel->scroll++;
      }
      if (focus == FOCUS_CODE)
      {
        code_scroll_manual = 1;
      }
      if (panel->sel_start < 0)
      {
        int next_line = panel->scroll + 1;
        if (next_line >= max_items)
        {
          next_line = max_items - 1;
        }
        panel->sel_start = next_line;
        panel->sel_end = next_line;
      }
      else
      {
        int new_start = panel->sel_start + 1;
        if (new_start >= max_items)
        {
          new_start = max_items - 1;
        }
        if (new_start >= panel->scroll + focus_height)
        {
          panel->scroll = new_start - focus_height + 1;
        }
        panel->sel_start = new_start;
        panel->sel_end = new_start;
      }
      continue;
    }
    if (key == KEY_SR) /* Shift+Up (scroll-backward, ex. ESC [1;2A sous xterm) */
    {
      panel_extend_up(panel, max_items, focus_height);
      if (focus == FOCUS_CODE)
      {
        code_scroll_manual = 1;
      }
      continue;
    }
    if (key == KEY_SF) /* Shift+Down (scroll-forward, ex. ESC [1;2B sous xterm) */
    {
      panel_extend_down(panel, max_items, focus_height);
      if (focus == FOCUS_CODE)
      {
        code_scroll_manual = 1;
      }
      continue;
    }
    if (key == KEY_PPAGE) /* Page Up */
    {
      panel->scroll = panel->scroll > focus_height ? panel->scroll - focus_height : 0;
      if (focus == FOCUS_CODE)
      {
        code_scroll_manual = 1;
      }
      continue;
    }
    if (key == KEY_NPAGE) /* Page Down */
    {
      if (panel->scroll + focus_height <= max_items)
      {
        panel->scroll += focus_height;
      }
      if (focus == FOCUS_CODE)
      {
        code_scroll_manual = 1;
      }
      continue;
    }
    if (key == KEY_HOME)
    {
      panel->scroll = 0;
      if (focus == FOCUS_CODE)
      {
        code_scroll_manual = 1;
      }
      continue;
    }
    if (key == KEY_END)
    {
      panel->scroll = max_items > focus_height ? max_items - focus_height : 0;
      if (focus == FOCUS_CODE)
      {
        code_scroll_manual = 1;
      }
      continue;
    }
    if (key == cfg->key_copy_code || key == cfg->key_copy_vars || key == cfg->key_copy_results)
    {
      if (exec_control_is_parked(ctl))
      {
        handle_clipboard(app, key, cfg);
      }
    }
    else if (key == cfg->key_copy_selection) /* Copier la selection du panneau focusse */
    {
      if (exec_control_is_parked(ctl))
      {
        copy_selection_to_clipboard(focus, app, panel->sel_start, panel->sel_end);
      }
    }
    else if (key == cfg->key_clear_selection) /* Effacer la selection */
    {
      panel_clear_selection(panel);
    }
    else if (key == cfg->key_wrap && focus != FOCUS_CODE)
    {
      /* Wrap des longues lignes des panneaux Variables/Resultats
       * (continuation "> ") ; etat local a la boucle, comme paused :
       * jamais dans App. */
      wrap_lines = !wrap_lines;
    }
    else if (key == cfg->key_help || key == '?')
    {
      draw_help(stdscr, cols, rows, cfg);
    }
    else if (key == cfg->key_open)
    {
      /* Ouvrir le navigateur de fichiers pour choisir un fichier, puis le
       * charger et redemarrer l'execution sur le nouvel etat.
       * Le navigateur s'affiche immédiatement ; le worker n'est arrete que
       * si un fichier est effectivement charge. */
      char chosen_path[FB_MAX_PATH];
      if (ui_browse_file(cfg, chosen_path, sizeof(chosen_path)) == 0)
      {
        if (file_load(chosen_path, app) == 0)
        {
          /* Memoriser le répertoire du fichier chargé comme répertoire
           * par défaut du navigateur au prochain lancement. */
          char dir_buf[FB_MAX_PATH];
          const char* slash = strrchr(chosen_path, '/');
          if (slash)
          {
            size_t dir_len = (size_t) (slash - chosen_path);
            if (dir_len == 0)
            {
              strncpy(dir_buf, "/", sizeof(dir_buf) - 1);
            }
            else
            {
              strncpy(dir_buf, chosen_path, dir_len);
              dir_buf[dir_len] = '\0';
            }
          }
          else
          {
            strncpy(dir_buf, ".", sizeof(dir_buf) - 1);
          }
          dir_buf[sizeof(dir_buf) - 1] = '\0';
          config_set_last_dir(cfg, dir_buf, &app->logger);
          /* Arreter le worker avant de modifier l'etat de App. */
          exec_control_stop(ctl);
          exec_control_destroy(ctl);
          reset_exec(app);
          ctl = exec_control_create(app);
          exec_control_start(ctl);
          /* Nouveau programme : l'auto-run de l'ancien ne doit pas se
           * declencher sur le nouveau fichier charge. */
          auto_run = 0;
          paused = 0;
          last_grant_ms = 0;
          /* Nouveau programme : les points d'arret de l'ancien ne signifient rien. */
          memset(breakpoints, 0, sizeof(breakpoints));
          bp_hit_seq = -1;
          step_over_frames = -1;
          code_scroll_manual = 0;
          for (int idx = 0; idx < 3; idx++)
          {
            panel_reset(&panels[idx]);
          }
        }
        else
        {
          /* Message d'erreur dans une petite fenetre modale centree */
          int err_h = 4;
          int err_w = (int) strlen(chosen_path) + 40;
          if (err_w > cols - 4)
          {
            err_w = cols - 4;
          }
          if (err_w < 40)
          {
            err_w = 40;
          }
          if (err_w > cols)
          {
            err_w = cols;
          }
          if (err_h > rows)
          {
            err_h = rows;
          }
          int err_y = (rows - err_h) / 2;
          int err_x = (cols - err_w) / 2;
          if (err_y < 0)
          {
            err_y = 0;
          }
          if (err_x < 0)
          {
            err_x = 0;
          }
          WINDOW* err = newwin(err_h, err_w, err_y, err_x);
          if (err)
          {
            wbkgd(err, COLOR_PAIR(4));
            box(err, 0, 0);
            mvwprintw(err, 1, (err_w - 22) / 2, " Erreur de chargement ");
            mvwprintw(err, 2, 2, "Impossible de charger: %s", chosen_path);
            mvwprintw(err, 3, 2, "Appuyez sur une touche pour continuer.");
            wrefresh(err);
            (void) wgetch(err);
            delwin(err);
            /* Redessiner l ecran principal pour effacer toute trace de la fenetre derreur */
            touchwin(stdscr);
            wrefresh(stdscr);
          }
        }
      }
    }
    else if (key == KEY_RESIZE)
    {
      ResizeWindows resize_wins = {&wcode, &wvar, &wres, &wstatus};
      handle_resize(&resize_wins, &leftw, &rtoph, &rows, &cols);
      wins[FOCUS_CODE] = wcode;
      wins[FOCUS_VARS] = wvar;
      wins[FOCUS_RESULTS] = wres;
    }
    else if (key == cfg->key_quit)
    {
      exec_control_stop(ctl);
      break;
    }
    else if (key == cfg->key_step)
    {
      step_over_frames = -1; /* un pas manuel prend le relais du pas par-dessus */
      if (!exec_control_is_done(ctl))
      {
        exec_control_grant_step(ctl);
      }
    }
    else if (key == cfg->key_run)
    {
      step_over_frames = -1;
      auto_run = 1;
      paused = 0;
      last_grant_ms = 0;
    }
    else if (key == cfg->key_pause)
    {
      paused = !paused;
    }
    else if (key == cfg->key_reset)
    {
      exec_control_stop(ctl);
      reset_exec(app);
      exec_control_start(ctl);
      auto_run = 0;
      paused = 0;
      step_over_frames = -1;
      bp_hit_seq = -1;
      code_scroll_manual = 0;
      for (int idx = 0; idx < 3; idx++)
      {
        panel_reset(&panels[idx]);
      }
    }
    else if (key == cfg->key_breakpoint)
    {
      /* Point d'arret : si le panneau Code a une selection active, on l'utilise ;
       * sinon on prend la ligne ou le worker est gare (PC). */
      if (exec_control_is_parked(ctl))
      {
        int line = 0;
        if (focus == FOCUS_CODE && panels[FOCUS_CODE].sel_start >= 0)
        {
          line = ui_selected_code_src_line(app, &panels[FOCUS_CODE]);
        }
        else
        {
          line = ui_current_src_line(app);
        }
        if (line > 0)
        {
          (void) ui_breakpoint_toggle(breakpoints, MAX_LINES, line);
        }
      }
    }
    else if (key == cfg->key_clear_breakpoints)
    {
      /* Effacer tous les points d'arret du fichier courant. */
      ui_breakpoint_clear_all(breakpoints, MAX_LINES);
    }
    else if (key == cfg->key_step_over)
    {
      if (exec_control_is_parked(ctl) && !exec_control_is_done(ctl))
      {
        step_over_frames = app->nframes;
      }
    }
    else if (key == cfg->key_speed_up)
    {
      speed_ms -= 50;
      if (speed_ms < 10)
      {
        speed_ms = 10;
      }
    }
    else if (key == cfg->key_speed_down)
    {
      speed_ms += 50;
    }
  }
  exec_control_destroy(ctl);
}
