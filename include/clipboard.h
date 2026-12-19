/**
 * @file clipboard.h
 * @brief Gestion du presse-papier système (xclip/pbcopy)
 * @details Copie du code, variables, résultats ou sélection courante.
 */
#ifndef CLIPBOARD_H
#define CLIPBOARD_H

#include "../include/ui.h"
#include <stdio.h>

void copy_selection_to_clipboard(FocusPanel focus, App* app, int sel_start, int sel_end);
void handle_clipboard(App* app, int key, const Config* cfg);
/* Formats one variable as a clipboard line (record, array or scalar);
 * exposed so unit tests can capture the text on a temporary file. */
void clipboard_format_var(FILE* clip, const App* app, const Var* var_ptr);

#endif
