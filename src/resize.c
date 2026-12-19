/**
 * @file resize.c
 * @brief Gestion du redimensionnement terminal ncurses
 * @details Recrée les fenêtres aux nouvelles dimensions (bornées pour
 * rester valides sur les terminaux minuscules).
 */
#include "../include/resize.h"
#include <ncurses.h>

void handle_resize(ResizeWindows* wins, int* leftw, int* rtoph, int* rows, int* cols)
{
  getmaxyx(stdscr, *rows, *cols);
  delwin(*wins->wcode);
  delwin(*wins->wvar);
  delwin(*wins->wres);
  delwin(*wins->wstatus);
  if (*rows < 3)
  {
    *rows = 3;
  }
  if (*cols < 3)
  {
    *cols = 3;
  }
  *leftw = *cols * 2 / 3;
  if (*leftw < 1)
  {
    *leftw = 1;
  }
  if (*leftw > *cols - 1)
  {
    *leftw = *cols - 1;
  }
  *rtoph = *rows / 2;
  if (*rtoph < 1)
  {
    *rtoph = 1;
  }
  if (*rtoph > *rows - 2)
  {
    *rtoph = *rows - 2;
  }
  *wins->wcode = newwin(*rows - 1, *leftw, 0, 0);
  *wins->wvar = newwin(*rtoph, *cols - *leftw, 0, *leftw);
  *wins->wres = newwin(*rows - 1 - *rtoph, *cols - *leftw, *rtoph, *leftw);
  *wins->wstatus = newwin(1, *cols, *rows - 1, 0);
}
