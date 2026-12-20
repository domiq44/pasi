/**
 * @file resize.h
 * @brief Gestion du redimensionnement terminal ncurses
 * @details Recrée les fenêtres aux nouvelles dimensions.
 */
#ifndef RESIZE_H
#define RESIZE_H

#include <ncurses.h>

/**
 * @brief Regroupe les fenêtres ncurses du terminal.
 * @details wcode, wvar, wres, wstatus pointent sur les fenêtres des panneaux
 * Code, Variables, Résultats et Statut.
 */
typedef struct
{
  WINDOW** wcode;   /**< fenêtre du panneau Code. */
  WINDOW** wvar;    /**< fenêtre du panneau Variables. */
  WINDOW** wres;    /**< fenêtre du panneau Résultats. */
  WINDOW** wstatus; /**< fenêtre de la barre de statut. */
} ResizeWindows;

/**
 * @brief Recalcule la géométrie des panneaux après un SIGWINCH.
 * @param wins[in,out] structures de fenêtres (non NULL).
 * @param leftw[in,out] largeur du panneau Code.
 * @param rtoph[in,out] hauteur du panneau Résultats.
 * @param rows[in,out] nombre total de lignes du terminal.
 * @param cols[in,out] nombre total de colonnes du terminal.
 * @details Recrée les fenêtres aux nouvelles dimensions et ajuste les
 *         pointeurs de largeur/hauteur en conséquence.
 */
void handle_resize(ResizeWindows* wins, int* leftw, int* rtoph, int* rows, int* cols);

#endif
