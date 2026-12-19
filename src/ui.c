/**
 * @file ui.c
 * @brief Implémentation de l'interface de dessin ncurses
 * @details Centralise toutes les fonctions d'affichage : code, variables, résultats,
 * barre de statut, écran d'aide.
 */
#include "../include/ui.h"
#include "../include/app.h"
#include "../include/config.h"
#include "../include/log.h"
#include "../include/vm.h"
#include "../include/resize.h"
#include "../include/clipboard.h"
#include "../include/file.h"
#include "../include/file_browser.h"
#include <ctype.h>
#include <string.h>

/* Listes de mots-cles pour la coloration syntaxique, par categorie :
 * ui_highlight_token() retourne l'indice de la liste qui contient le
 * token (+1), 0 pour un identifiant ordinaire. Les constructions du
 * sous-ensemble cible non encore executees (Fonction/Procedure/
 * Enregistrement et leurs fermants, Retourner) figurent en mots-cles :
 * les exemples data/33 a 50 qui les utilisent sont colores des
 * aujourd'hui, sans pretendre qu'ils s'executent. */
static const char* const kw_control[] = {
    "Algorithm",
    "Algorithme",
    "Begin",
    "Debut",
    "End",
    "Fin",
    "If",
    "Si",
    "Then",
    "Alors",
    "Else",
    "Sinon",
    "EndIf",
    "FinSi",
    "While",
    "TantQue",
    "Do",
    "Faire",
    "EndWhile",
    "FinTantQue",
    "For",
    "Pour",
    "To",
    "A",
    "From",
    "De",
    "Step",
    "Pas",
    "EndFor",
    "FinPour",
    "Next",
    "Repeat",
    "Repeter",
    "Until",
    "Jusqu",
    "Jusqu'a",
    "Variable",
    "Variables",
    "Declare",
    "Afficher",
    "Output",
    "Ecrire",
    "écrire",
    "Lire",
    "Read",
    "Fonction",
    "Function",
    "Procedure",
    "procédure",
    "FinFonction",
    "EndFunction",
    "FinProcedure",
    "FinProcédure",
    "EndProcedure",
    "Enregistrement",
    "Record",
    "FinEnregistrement",
    "EndRecord",
    "Type",
    "Retourner",
    "Return",
    NULL,
};
static const char* const kw_types[] = {
    "Integer", "Entier", "Real",    "Reel",    "réel",    "Double", "String",
    "Chaine",  "chaîne", "Boolean", "Booleen", "booléen", NULL,
};
static const char* const kw_bool[] = {
    "Vrai", "Faux", "True", "False", NULL,
};
static const char* const kw_builtin[] = {
    "Et", "Ou", "Non", "And", "Or", "Not", "Mod", "Div", NULL,
};

/* True when lowered (with É/À folded to é/à) is in table. */
static int token_in_list(const char* const* table, const char* lowered)
{
  for (int list_idx = 0; table[list_idx]; list_idx++)
  {
    if (!strcasecmp(lowered, table[list_idx]))
    {
      return 1;
    }
  }
  return 0;
}

int ui_highlight_token(const char* ident)
{
  if (!ident || !*ident)
  {
    return 0;
  }
  char lowered[128];
  size_t ident_len = strlen(ident);
  if (ident_len >= sizeof(lowered))
  {
    return 0;
  }
  memcpy(lowered, ident, ident_len + 1);
  /* tolower/strcasecmp en locale C laissent les octets >= 0x80 intacts :
   * replier manuellement É (C3 89) -> é (C3 A9) et À (C3 80) -> à (C3 A0),
   * comme classify() dans parser.c. */
  for (int byte_idx = 0; lowered[byte_idx]; byte_idx++)
  {
    unsigned char current_byte = (unsigned char) lowered[byte_idx];
    unsigned char next_byte = (unsigned char) lowered[byte_idx + 1];
    if (current_byte == 0xC3 && next_byte == 0x89)
    {
      lowered[byte_idx + 1] = (char) 0xA9;
    }
    else if (current_byte == 0xC3 && next_byte == 0x80)
    {
      lowered[byte_idx + 1] = (char) 0xA0;
    }
  }
  if (token_in_list(kw_control, lowered))
  {
    return 1;
  }
  if (token_in_list(kw_types, lowered))
  {
    return 2;
  }
  if (token_in_list(kw_bool, lowered))
  {
    return 3;
  }
  if (token_in_list(kw_builtin, lowered))
  {
    return 4;
  }
  return 0;
}

static void ui_draw_code(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                         int sel_end, const unsigned char* breakpoints)
{
  if (!win || !app)
  {
    return;
  }
  werase(win);
  if (focused)
  {
    wattron(win, A_BOLD);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Code ^v ");
    wattroff(win, A_BOLD);
  }
  else
  {
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Code ");
  }
  int height = getmaxy(win) - 2;
  int start = scroll_offset;
  if (start < 0)
  {
    start = 0;
  }
  if (start + height > app->nstmts)
  {
    start = app->nstmts - height;
  }
  if (start < 0)
  {
    start = 0;
  }

  for (int i = 0; i < height && start + i < app->nstmts; i++)
  {
    int idx = start + i;
    int line_selected = 0;
    if (focused && sel_start >= 0 && sel_end >= 0)
    {
      int start_sel = sel_start < sel_end ? sel_start : sel_end;
      int end_sel = sel_start < sel_end ? sel_end : sel_start;
      if (idx >= start_sel && idx <= end_sel)
      {
        line_selected = 1;
      }
    }
    if (idx == app->pc)
    {
      wattron(win, A_REVERSE);
    }
    int disp_line = app->stmts[idx].src_line > 0 ? app->stmts[idx].src_line : idx + 1;
    /* Marqueur de ligne courante (PC) : '>' en colonne 1 (après la bordure gauche). */
    mvwprintw(win, i + 1, 1, "%c", idx == app->pc ? '>' : ' ');
    /* Marqueur de point d'arret dans la marge (colonne 2, avant le numero) ;
     * breakpoints NULL = aucun point d'arret (tests). */
    mvwprintw(win, i + 1, 2, "%c", ui_breakpoint_at(breakpoints, MAX_LINES, disp_line) ? 'B' : ' ');
    mvwprintw(win, i + 1, 3, "%4d ", disp_line);
    if (line_selected && idx != app->pc)
    {
      wattron(win, A_REVERSE);
    }
    const char* raw_line = app->stmts[idx].raw;
    int col = 8;
    wmove(win, i + 1, col);

    int in_str = 0;
    int in_comment = 0;
    char ident[128];
    int ident_idx = 0;

    for (int char_idx = 0;; char_idx++)
    {
      char current_char = raw_line[char_idx];
      char next_char = raw_line[char_idx + 1];
      int isident = isalnum((unsigned char) current_char) || current_char == '_' ||
                    current_char == '\'' || (unsigned char) current_char >= 0x80;

      /* Handle comments */
      if (!in_str && !in_comment && current_char == '#')
      {
        in_comment = 1;
      }
      if (!in_str && !in_comment && current_char == '/' && next_char == '/')
      {
        in_comment = 1;
        char_idx++; /* consume second / */
      }

      if (in_comment)
      {
        wattron(win, COLOR_PAIR(13));
        waddch(win, current_char);
        if (current_char == '\0')
        {
          wattroff(win, COLOR_PAIR(13));
          break;
        }
        continue;
      }

      if (in_str)
      {
        wattron(win, COLOR_PAIR(7));
        if (current_char == '"')
        {
          waddch(win, current_char);
          wattroff(win, COLOR_PAIR(7));
          in_str = 0;
        }
        else if (current_char == '\0')
        {
          wattroff(win, COLOR_PAIR(7));
          break;
        }
        else if (current_char == '\\' && next_char != '\0')
        {
          waddch(win, current_char);
          waddch(win, next_char);
          char_idx++;
        }
        else
        {
          waddch(win, current_char);
        }
        if (current_char == '\0')
        {
          break;
        }
        continue;
      }

      if (isident)
      {
        if (ident_idx < 127)
        {
          ident[ident_idx++] = current_char;
        }
      }
      else
      {
        if (ident_idx > 0)
        {
          ident[ident_idx] = 0;
          /* Categories : 0=variable, 1=keyword, 2=type, 3=boolean, 4=builtin */
          int token_type = ui_highlight_token(ident);

          static const struct
          {
            int pair;
            int attr;
          } token_colors[] = {
              {10, 0},      /* 0: variable */
              {5, A_BOLD},  /* 1: keyword */
              {6, 0},       /* 2: type */
              {11, A_BOLD}, /* 3: boolean */
              {12, 0},      /* 4: builtin */
          };
          int pair = token_colors[token_type].pair;
          int attr = token_colors[token_type].attr;
          wattron(win, (int) (COLOR_PAIR(pair) | (unsigned) attr));
          wprintw(win, "%s", ident);
          wattroff(win, (int) (COLOR_PAIR(pair) | (unsigned) attr));
          ident_idx = 0;
        }

        /* Handle operators and punctuation */
        if (current_char == '"')
        {
          in_str = 1;
          wattron(win, COLOR_PAIR(7));
          waddch(win, current_char);
        }
        else if (current_char == '<' && next_char == '-')
        {
          wattron(win, COLOR_PAIR(9) | A_BOLD);
          wprintw(win, "<-");
          wattroff(win, COLOR_PAIR(9) | A_BOLD);
          char_idx++; /* consume - */
        }
        else if ((current_char == '<' && (next_char == '>' || next_char == '=')) ||
                 (current_char == '>' && next_char == '='))
        {
          wattron(win, COLOR_PAIR(9));
          waddch(win, current_char);
          waddch(win, next_char);
          wattroff(win, COLOR_PAIR(9));
          char_idx++; /* consume second char */
        }
        else if (current_char == '+' || current_char == '-' || current_char == '*' ||
                 current_char == '/' || current_char == '%' || current_char == '=' ||
                 current_char == '<' || current_char == '>' || current_char == '(' ||
                 current_char == ')' || current_char == ',' || current_char == ':' ||
                 current_char == ';')
        {
          int is_operator = (current_char == '+' || current_char == '-' || current_char == '*' ||
                             current_char == '/' || current_char == '%' || current_char == '=' ||
                             current_char == '<' || current_char == '>');
          if (is_operator)
          {
            wattron(win, COLOR_PAIR(9));
          }
          waddch(win, current_char);
          if (is_operator)
          {
            wattroff(win, COLOR_PAIR(9));
          }
        }
        else if (current_char == '\0')
        {
        }
        else if (isdigit((unsigned char) current_char) ||
                 (current_char == '.' && isdigit((unsigned char) next_char)))
        {
          /* Number literal - collect full number */
          wattron(win, COLOR_PAIR(8));
          waddch(win, current_char);
          int num_idx = char_idx + 1;
          while (raw_line[num_idx] &&
                 (isdigit((unsigned char) raw_line[num_idx]) || raw_line[num_idx] == '.' ||
                  (raw_line[num_idx] == 'e' || raw_line[num_idx] == 'E')))
          {
            waddch(win, raw_line[num_idx]);
            num_idx++;
          }
          wattroff(win, COLOR_PAIR(8));
          char_idx = num_idx - 1;
        }
        else
        {
          waddch(win, current_char);
        }
        if (current_char == '\0')
        {
          break;
        }
      }
      if (current_char == '\0')
      {
        break;
      }
    }
    wattroff(win, COLOR_PAIR(7));
    wattroff(win, COLOR_PAIR(13));
    if (idx == app->pc)
    {
      wattroff(win, A_REVERSE);
    }
    if (line_selected && idx != app->pc)
    {
      wattroff(win, A_REVERSE);
    }
  }
  wrefresh(win);
}

/* Tronque buf a inner_width caracteres max (ellipsis "..." si tronque) :
 * sans cela mvwprintw reboucle sur la ligne suivante et decale le panneau. */
static void truncate_to_width(char* buf, int inner_width)
{
  if (!buf || inner_width <= 0)
  {
    return;
  }
  if ((int) strlen(buf) <= inner_width)
  {
    return;
  }
  if (inner_width > 3)
  {
    buf[inner_width - 3] = '.';
    buf[inner_width - 2] = '.';
    buf[inner_width - 1] = '.';
    buf[inner_width] = '\0';
  }
  else
  {
    buf[inner_width] = '\0';
  }
}

/* Profondeur de la frame contenant le slot var_idx (-1 si globale) :
 * frame_bases croissant, la frame d'un slot est la derniere base <= idx. */
static int var_frame_depth(const App* app, int var_idx)
{
  int depth = -1;
  for (int frame_idx = 0; frame_idx < app->nframes; frame_idx++)
  {
    if (var_idx >= app->frame_bases[frame_idx])
    {
      depth = frame_idx;
    }
  }
  return depth;
}

static void ui_draw_vars(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                         int sel_end, int wrap) // NOLINT(bugprone-easily-swappable-parameters)
{
  if (!win || !app)
  {
    return;
  }
  werase(win);
  if (focused)
  {
    wattron(win, A_BOLD);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Variables ^v ");
    wattroff(win, A_BOLD);
  }
  else
  {
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Variables ");
  }
  int height = getmaxy(win) - 2;
  int inner_width = getmaxx(win) - 2;
  int max_vars = app->nvars;
  int row = 1;
  for (int var_idx = scroll_offset; var_idx < max_vars && row < height + 1; var_idx++)
  {
    int line_selected = 0;
    if (focused && sel_start >= 0 && sel_end >= 0)
    {
      int start_sel = sel_start < sel_end ? sel_start : sel_end;
      int end_sel = sel_start < sel_end ? sel_end : sel_start;
      if (var_idx >= start_sel && var_idx <= end_sel)
      {
        line_selected = 1;
      }
    }
    char buf[1024];
    if (app->vars[var_idx].record_type >= 0 && app->vars[var_idx].elems &&
        app->vars[var_idx].record_type < app->nrecord_types)
    {
      const RecordType* rectype = &app->record_types[app->vars[var_idx].record_type];
      int used = snprintf(buf, sizeof(buf), "%s : %s {", app->vars[var_idx].name, rectype->name);
      int field_count = app->vars[var_idx].record_len < rectype->nfields
                            ? app->vars[var_idx].record_len
                            : rectype->nfields;
      for (int field_idx = 0; field_idx < field_count && used < (int) sizeof(buf) - 24; field_idx++)
      {
        Value elem = app->vars[var_idx].elems[field_idx];
        const char* separator = field_idx > 0 ? ", " : "";
        if (elem.type == V_INT)
        {
          used += snprintf(buf + used, sizeof(buf) - (size_t) used, "%s%s=%d", separator,
                           rectype->fields[field_idx].name, elem.i);
        }
        else if (elem.type == V_DOUBLE)
        {
          used += snprintf(buf + used, sizeof(buf) - (size_t) used, "%s%s=%.10g", separator,
                           rectype->fields[field_idx].name, elem.d);
        }
        else if (elem.type == V_STR)
        {
          used += snprintf(buf + used, sizeof(buf) - (size_t) used, "%s%s=%s", separator,
                           rectype->fields[field_idx].name, elem.s);
        }
        else
        {
          used += snprintf(buf + used, sizeof(buf) - (size_t) used, "%s%s=%s", separator,
                           rectype->fields[field_idx].name, elem.b ? "Vrai" : "Faux");
        }
      }
      snprintf(buf + used, sizeof(buf) - (size_t) used, "}");
    }
    else if (app->vars[var_idx].array_dims[0] > 0 && app->vars[var_idx].elems)
    {
      int total = app->vars[var_idx].array_dims[0] *
                  (app->vars[var_idx].array_dims[1] > 0 ? app->vars[var_idx].array_dims[1] : 1);
      int used = snprintf(buf, sizeof(buf), "%s[%d%s%d] =", app->vars[var_idx].name,
                          app->vars[var_idx].array_dims[0],
                          app->vars[var_idx].array_dims[1] > 0 ? "][" : "",
                          app->vars[var_idx].array_dims[1]);
      int elem_idx = 0;
      for (; elem_idx < total && used < (int) sizeof(buf) - 16; elem_idx++)
      {
        Value elem = app->vars[var_idx].elems[elem_idx];
        if (elem.type == V_INT)
        {
          used += snprintf(buf + used, sizeof(buf) - (size_t) used, " %d", elem.i);
        }
        else if (elem.type == V_DOUBLE)
        {
          used += snprintf(buf + used, sizeof(buf) - (size_t) used, " %.10g", elem.d);
        }
        else if (elem.type == V_STR)
        {
          used += snprintf(buf + used, sizeof(buf) - (size_t) used, " %s", elem.s);
        }
        else
        {
          used +=
              snprintf(buf + used, sizeof(buf) - (size_t) used, " %s", elem.b ? "Vrai" : "Faux");
        }
      }
      if (elem_idx < total && used < (int) sizeof(buf) - 5)
      {
        snprintf(buf + used, sizeof(buf) - (size_t) used, " ...");
      }
    }
    else if (app->vars[var_idx].val.type == V_INT)
    {
      snprintf(buf, sizeof(buf), "%s = %d", app->vars[var_idx].name, app->vars[var_idx].val.i);
    }
    else if (app->vars[var_idx].val.type == V_DOUBLE)
    {
      snprintf(buf, sizeof(buf), "%s = %.10g", app->vars[var_idx].name, app->vars[var_idx].val.d);
    }
    else if (app->vars[var_idx].val.type == V_STR)
    {
      snprintf(buf, sizeof(buf), "%s = %s", app->vars[var_idx].name, app->vars[var_idx].val.s);
    }
    else
    {
      snprintf(buf, sizeof(buf), "%s = %s", app->vars[var_idx].name,
               app->vars[var_idx].val.b ? "Vrai" : "Faux");
    }
    int frame_depth = var_frame_depth(app, var_idx);
    if (frame_depth >= 0)
    {
      char prefix[16];
      snprintf(prefix, sizeof(prefix), "[f%d] ", frame_depth + 1);
      size_t prefix_len = strlen(prefix);
      size_t buf_len = strlen(buf);
      if (buf_len + prefix_len < sizeof(buf))
      {
        memmove(buf + prefix_len, buf, buf_len + 1);
        memcpy(buf, prefix, prefix_len);
        buf[buf_len + prefix_len] = '\0';
      }
    }
    if (!wrap)
    {
      truncate_to_width(buf, inner_width);
    }
    int reverse_row =
        line_selected || (focused && sel_start < 0 && var_idx == scroll_offset + row - 1);
    int buf_len_total = (int) strlen(buf);
    int offset = 0;
    do
    {
      if (row >= height + 1)
      {
        break;
      }
      int use_marker = wrap && offset > 0 && inner_width > 2;
      int capacity = inner_width - (use_marker ? 2 : 0);
      if (capacity <= 0)
      {
        break;
      }
      int chunk_len = buf_len_total - offset;
      if (chunk_len > capacity)
      {
        chunk_len = capacity;
      }
      if (reverse_row)
      {
        wattron(win, A_REVERSE);
      }
      if (use_marker)
      {
        mvwprintw(win, row, 1, "> %.*s", chunk_len, buf + offset);
      }
      else
      {
        mvwprintw(win, row, 1, "%.*s", chunk_len, buf + offset);
      }
      row++;
      if (reverse_row)
      {
        wattroff(win, A_REVERSE);
      }
      offset += chunk_len;
    } while (wrap && offset < buf_len_total);
  }
  wrefresh(win);
}

static void ui_draw_results(WINDOW* win, const App* app, int scroll_offset, bool focused,
                            // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
                            int sel_start, int sel_end, int wrap)
{
  if (!win || !app)
  {
    return;
  }
  werase(win);
  if (focused)
  {
    wattron(win, A_BOLD);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Resultats ^v ");
    wattroff(win, A_BOLD);
  }
  else
  {
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Resultats ");
  }
  int height = getmaxy(win) - 2;
  int inner_width = getmaxx(win) - 2;
  if (height < 0)
  {
    height = 0;
  }
  char copy[4096];
  snprintf(copy, sizeof(copy), "%s", app->results);
  char* lines[256];
  int num_lines = 0;
  char* save = NULL;
  char* token = strtok_r(copy, "\n", &save);
  while (token && num_lines < 256)
  {
    lines[num_lines++] = token;
    token = strtok_r(NULL, "\n", &save);
  }
  if (scroll_offset > num_lines - height)
  {
    scroll_offset = num_lines > height ? num_lines - height : 0;
  }
  if (scroll_offset < 0)
  {
    scroll_offset = 0;
  }
  int row = 1;
  wattron(win, COLOR_PAIR(3));
  for (int i = scroll_offset; i < num_lines && row < height + 1; i++)
  {
    int line_selected = 0;
    if (focused && sel_start >= 0 && sel_end >= 0)
    {
      int start_sel = sel_start < sel_end ? sel_start : sel_end;
      int end_sel = sel_start < sel_end ? sel_end : sel_start;
      if (i >= start_sel && i <= end_sel)
      {
        line_selected = 1;
      }
    }
    if (!wrap)
    {
      truncate_to_width(lines[i], inner_width);
    }
    int reverse_row = line_selected || (focused && sel_start < 0 && i == scroll_offset + row - 1);
    int line_len = (int) strlen(lines[i]);
    int offset = 0;
    do
    {
      if (row >= height + 1)
      {
        break;
      }
      int use_marker = wrap && offset > 0 && inner_width > 2;
      int capacity = inner_width - (use_marker ? 2 : 0);
      if (capacity <= 0)
      {
        break;
      }
      int chunk_len = line_len - offset;
      if (chunk_len > capacity)
      {
        chunk_len = capacity;
      }
      if (reverse_row)
      {
        wattroff(win, COLOR_PAIR(3));
        wattron(win, A_REVERSE | COLOR_PAIR(3));
      }
      if (use_marker)
      {
        mvwprintw(win, row, 1, "> %.*s", chunk_len, lines[i] + offset);
      }
      else
      {
        mvwprintw(win, row, 1, "%.*s", chunk_len, lines[i] + offset);
      }
      row++;
      if (reverse_row)
      {
        wattroff(win, A_REVERSE | COLOR_PAIR(3));
        wattron(win, COLOR_PAIR(3));
      }
      offset += chunk_len;
    } while (wrap && offset < line_len);
  }
  wattroff(win, COLOR_PAIR(3));
  wrefresh(win);
}

static void ui_draw_status(WINDOW* win, App* app,
                           int speed_ms, // NOLINT(bugprone-easily-swappable-parameters)
                           int cols,
                           FocusPanel focus, // NOLINT(bugprone-easily-swappable-parameters)
                           int bp_count)     // NOLINT(bugprone-easily-swappable-parameters)
{
  if (!win || !app)
  {
    return;
  }
  if (focus < FOCUS_CODE || focus > FOCUS_RESULTS)
  {
    focus = FOCUS_CODE;
  }
  wattron(win, COLOR_PAIR(4));
  const char* focus_names[3] = {"Code", "Variables", "Resultats"};
  /* Minimal status: focus, speed, PC, strict mode, counted errors and the
   * last stored error so interactive users see failures without --log. */
  char buf[256];
  int used = snprintf(buf, sizeof(buf), "[%s] speed=%dms pc=%d/%d%s  [h]help", focus_names[focus],
                      speed_ms, app->pc + 1, app->nstmts, app->strict_vars ? " [STRICT]" : "");
  if (app->nframes > 0 && used > 0 && used < (int) sizeof(buf))
  {
    used += snprintf(buf + used, sizeof(buf) - (size_t) used, " frames=%d", app->nframes);
  }
  if (bp_count > 0 && used > 0 && used < (int) sizeof(buf))
  {
    used += snprintf(buf + used, sizeof(buf) - (size_t) used, " bp=%d", bp_count);
  }
  if (app->source_file[0] && used > 0 && used < (int) sizeof(buf))
  {
    used += snprintf(buf + used, sizeof(buf) - (size_t) used, " file=%s", app->source_file);
  }
  if (app->error_count > 0 && used > 0 && used < (int) sizeof(buf))
  {
    used += snprintf(buf + used, sizeof(buf) - (size_t) used, " ERR=%d", app->error_count);
  }
  if (app_stored_error_count(app) > 0 && used > 0 && used < (int) sizeof(buf))
  {
    const char* last_error = app_stored_error_message(app, app_stored_error_count(app) - 1);
    snprintf(buf + used, sizeof(buf) - (size_t) used, " last: %s", last_error);
  }
  if (cols > 0 && (int) strlen(buf) >= cols)
  {
    /* Hard cut with an ellipsis when the terminal is too narrow. */
    if (cols - 1 > 3)
    {
      buf[cols - 4] = '.';
      buf[cols - 3] = '.';
      buf[cols - 2] = '.';
    }
    buf[cols - 1] = '\0';
  }
  mvwprintw(win, 0, 0, "%s", buf);
  wclrtoeol(win);
  wattroff(win, COLOR_PAIR(4));
  wrefresh(win);
}

static void ui_draw_help(WINDOW* parent, int cols, // NOLINT(bugprone-easily-swappable-parameters)
                         int rows, const Config* cfg)
{
  if (!parent || !cfg)
  {
    return;
  }
  /* Calculer la hauteur necessaire dynamiquement en comptant les lignes
   * d'aide reelles (identique a la logique d'affichage ci-dessous). */
  int help_w = 68;
  if (help_w > cols)
  {
    help_w = cols;
  }
  if (help_w < 1)
  {
    help_w = 1;
  }
  /* La largeur doit au moins permettre d'afficher le titre de version. */
  if (help_w < (int) strlen(" Pasi 1.0.0 ") + 4)
  {
    help_w = (int) strlen(" Pasi 1.0.0 ") + 4;
  }
  /* Hauteur = lignes de contenu + 2 bordures + 1 marge */
  int content_lines = 0;
  content_lines++;    /* Navigation: */
  content_lines += 5; /* 5 lignes navigation */
  content_lines++;    /* empty */
  content_lines++;    /* Execution: */
  content_lines += 7; /* 7 lignes execution (step, auto, pause, replay, bp, B, n, +/-, empty) */
  content_lines++;    /* Presse-papier: */
  content_lines += 4; /* 4 lignes presse-papier */
  content_lines++;    /* empty */
  content_lines++;    /* Fichier: */
  content_lines += 2; /* 2 lignes fichier */
  content_lines++;    /* empty */
  content_lines++;    /* Quitter / aide */
  int help_h = content_lines + 3; /* +2 bordures +1 marge */
  if (help_h > rows)
  {
    help_h = rows;
  }
  if (help_h < 1)
  {
    help_h = 1;
  }
  int help_y = (rows - help_h) / 2;
  int help_x = (cols - help_w) / 2;
  if (help_y < 0)
  {
    help_y = 0;
  }
  if (help_x < 0)
  {
    help_x = 0;
  }
  WINDOW* help = newwin(help_h, help_w, help_y, help_x);
  if (!help)
  {
    return;
  }
  wbkgd(help, COLOR_PAIR(4));
  box(help, 0, 0);
  char line[256];
  snprintf(line, sizeof(line), " Pasi %s ", PASI_VERSION);
  mvwprintw(help, 0, (help_w - (int) strlen(line)) / 2, "%s", line);
  int row = 1;
  mvwprintw(help, row++, 2, "Navigation:");
  snprintf(line, sizeof(line), "  Tab / Shift+Tab   Changer panneau (Code/Variables/Resultats)");
  mvwprintw(help, row++, 2, "%s", line);
  mvwprintw(help, row++, 2, "  Haut / Bas        Defiler le panneau actif");
  mvwprintw(help, row++, 2, "  Shift+Haut/Bas    Selectionner du texte");
  mvwprintw(help, row++, 2, "  PageHaut/PageBas  Defiler par page");
  mvwprintw(help, row++, 2, "  Origine / Fin     Debut / fin du panneau");
  row++;
  mvwprintw(help, row++, 2, "Execution:");
  snprintf(line, sizeof(line), "  %c                 Etape par etape",
           cfg->key_step == ' ' ? 'E' : cfg->key_step);
  mvwprintw(help, row++, 2, "%s", line);
  snprintf(line, sizeof(line), "  %c                 Auto-execution", cfg->key_run);
  mvwprintw(help, row++, 2, "%s", line);
  snprintf(line, sizeof(line), "  %c                 Pause / Reprise", cfg->key_pause);
  mvwprintw(help, row++, 2, "%s", line);
  snprintf(line, sizeof(line), "  %c                 Replay (reset)", cfg->key_reset);
  mvwprintw(help, row++, 2, "%s", line);
  mvwprintw(help, row++, 2, "  %c                 Point d'arret sur la ligne selectionnee",
            cfg->key_breakpoint);
  mvwprintw(help, row++, 2, "  %c                 Effacer tous les points d'arret",
            cfg->key_clear_breakpoints);
  mvwprintw(help, row++, 2, "  %c                 Pas par-dessus (saute le corps d'un appel)",
            cfg->key_step_over);
  snprintf(line, sizeof(line), "  %c / %c             Accelerer / Ralentir", cfg->key_speed_up,
           cfg->key_speed_down);
  row++;
  mvwprintw(help, row++, 2, "Presse-papier:");
  mvwprintw(help, row++, 2, "  %c / %c / %c       Copier tout le panneau (code/vars/resultats)",
            cfg->key_copy_code, cfg->key_copy_vars, cfg->key_copy_results);
  snprintf(line, sizeof(line), "  Ctrl+C            Copier la selection (%c configures)",
           cfg->key_copy_selection == 3 ? 'd' : 'n');
  mvwprintw(help, row++, 2, "%s", line);
  snprintf(line, sizeof(line), "  Echap             Effacer la selection (%c configures)",
           cfg->key_clear_selection == 27 ? 'd' : 'n');
  mvwprintw(help, row++, 2, "%s", line);
  snprintf(line, sizeof(line),
           "  w (Vars/Res.)     Wrap des longues lignes (variables/resultats) (%c configures)",
           cfg->key_wrap);
  row++;
  mvwprintw(help, row++, 2, "Fichier:");
  mvwprintw(help, row++, 2, "  %c                 Ouvrir / charger un autre fichier pseudo-code",
            cfg->key_open);
  row++;
  snprintf(line, sizeof(line), "  %c                 Quitter  |  h / ?  Afficher cette aide",
           cfg->key_quit);
  mvwprintw(help, row++, 2, "%s", line);
  wrefresh(help);
  /* Bloquer sur la touche pour que l'utilisateur puisse lire l'aide avant
   * qu'elle ne soit refermee et que l'ecran principal soit restaure. */
  wgetch(help);
  delwin(help);
  touchwin(parent);
  wrefresh(parent);
}

/* Public API */
void draw_code(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end,
               const unsigned char* breakpoints)
{
  ui_draw_code(win, app, scroll_offset, focused, sel_start, sel_end, breakpoints);
}

void draw_vars(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end,
               int wrap)
{
  ui_draw_vars(win, app, scroll_offset, focused, sel_start, sel_end, wrap);
}

void draw_results(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                  int sel_end, int wrap)
{
  ui_draw_results(win, app, scroll_offset, focused, sel_start, sel_end, wrap);
}

void draw_status(WINDOW* win, App* app, int speed_ms, int cols, FocusPanel focus, int bp_count)
{
  ui_draw_status(win, app, speed_ms, cols, focus, bp_count);
}

void draw_help(WINDOW* parent, int cols, int rows, const Config* cfg)
{
  ui_draw_help(parent, cols, rows, cfg);
}

/* ---------- Navigateur de fichiers (modale ncurses) ---------- */

/* Ouvre un navigateur de fichiers ncurses (modale centree) permettant a
 * l'utilisateur de parcourir l'arborescence et de choisir un fichier.
 * Le chemin du fichier selectionne est copie dans out_path (borne à
 * out_size). Retourne 0 si un fichier est selectionne, -1 si annulation.
 * Independante de App : seule la saisie du chemin est gérée ici. */
int ui_browse_file(const Config* cfg, char* out_path, size_t out_size)
{
  if (!cfg || !out_path || out_size == 0)
  {
    return -1;
  }
  int rows;
  int cols;
  getmaxyx(stdscr, rows, cols);

  const char* start_dir = config_get_last_dir(cfg);

  FileBrowser browser;
  fb_init(&browser, start_dir);
  if (fb_open(&browser, start_dir) != 0)
  {
    return -1;
  }

  /* Fenetre modale centree */
  int form_w = cols > 60 ? 60 : cols;
  int form_h = rows > 12 ? 14 : rows;
  if (form_w < 30)
  {
    form_w = 30;
  }
  if (form_h < 8)
  {
    form_h = 8;
  }
  int form_y = (rows - form_h) / 2;
  int form_x = (cols - form_w) / 2;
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
  nodelay(form, FALSE);

  int list_h = form_h - 6; /* titre + bordures + aide */
  if (list_h < 1)
  {
    list_h = 1;
  }
  int list_y = 3;

  int result = -1;
  int chosen = 0;

  while (!chosen)
  {
    werase(form);
    wbkgd(form, COLOR_PAIR(4));
    box(form, 0, 0);

    /* Titre : repertoire courant */
    char title[FB_MAX_PATH + 4];
    snprintf(title, sizeof(title), " %s ", browser.cwd);
    truncate_to_width(title, form_w - 4);
    wattron(form, A_BOLD);
    mvwprintw(form, 1, (form_w - (int) strlen(title)) / 2, "%s", title);
    wattroff(form, A_BOLD);

    /* Aide */
    char help[256];
    snprintf(help, sizeof(help),
             " Haut/Bas: naviguer | Entree: ouvrir/selectionner | "
             "Backspace: remonter | Echap: annuler");
    truncate_to_width(help, form_w - 4);
    mvwprintw(form, form_h - 2, 2, "%s", help);

    /* Liste des entrees */
    fb_ensure_visible(&browser, list_h);
    int start = browser.scroll;
    int end = start + list_h;
    if (end > browser.nentries)
    {
      end = browser.nentries;
    }
    int row = list_y;
    for (int i = start; i < end && row < form_h - 3; i++, row++)
    {
      const FbEntry* entry = fb_entry_at(&browser, i);
      if (!entry)
      {
        break;
      }
      char line[FB_NAME_LEN + 4];
      if (entry->type == FB_ENTRY_DIR)
      {
        snprintf(line, sizeof(line), "  %s/", entry->name);
      }
      else
      {
        snprintf(line, sizeof(line), "  %s", entry->name);
      }
      truncate_to_width(line, form_w - 6);
      if (i == browser.sel_idx)
      {
        wattron(form, A_REVERSE);
      }
      mvwprintw(form, row, 2, "%s", line);
      if (i == browser.sel_idx)
      {
        wattroff(form, A_REVERSE);
      }
    }
    wrefresh(form);

    int key = wgetch(form);
    switch (key)
    {
    case KEY_UP:
      fb_select_up(&browser);
      break;
    case KEY_DOWN:
      fb_select_down(&browser);
      break;
    case KEY_PPAGE:
      for (int i = 0; i < list_h && browser.sel_idx > 0; i++)
      {
        fb_select_up(&browser);
      }
      break;
    case KEY_NPAGE:
      for (int i = 0; i < list_h && browser.sel_idx < browser.nentries - 1; i++)
      {
        fb_select_down(&browser);
      }
      break;
    case KEY_HOME:
      browser.sel_idx = 0;
      break;
    case KEY_END:
      if (browser.nentries > 0)
      {
        browser.sel_idx = browser.nentries - 1;
      }
      break;
    case 10:
    case 13: /* Entree : ouvrir repertoire ou selectionner fichier */
    {
      if (browser.sel_idx >= 0 && browser.sel_idx < browser.nentries)
      {
        const FbEntry* entry = fb_entry_at(&browser, browser.sel_idx);
        if (entry->type == FB_ENTRY_DIR)
        {
          fb_open(&browser, entry->full_path);
        }
        else
        {
          strncpy(out_path, entry->full_path, out_size - 1);
          out_path[out_size - 1] = '\0';
          chosen = 1;
          result = 0;
        }
      }
      break;
    }
    case 127:
    case 8: /* Backspace : remonter */
      fb_go_up(&browser);
      break;
    case 27: /* Echap : annuler */
      chosen = 1;
      result = -1;
      break;
    default:
      break;
    }
  }

  delwin(form);
  touchwin(stdscr);
  wrefresh(stdscr);
  return result;
}

/* ---------- Initialisation / nettoyage ncurses ---------- */
/* Deplace dans src/ui_event.c : ui_init, ui_cleanup, ui_prompt_load, ui_run */
