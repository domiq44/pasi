/**
 * @file resize.h
 * @brief Gestion du redimensionnement terminal ncurses
 * @details Recrée les fenêtres aux nouvelles dimensions.
 */
#ifndef RESIZE_H
#define RESIZE_H

#include <ncurses.h>

typedef struct
{
  WINDOW** wcode;
  WINDOW** wvar;
  WINDOW** wres;
  WINDOW** wstatus;
} ResizeWindows;

void handle_resize(ResizeWindows* wins, int* leftw, int* rtoph, int* rows, int* cols);

#endif
