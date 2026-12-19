/**
 * @file clipboard.h
 * @brief Gestion du presse-papier système (xclip/pbcopy)
 * @details Copie du code, variables, résultats ou sélection courante.
 */
#ifndef CLIPBOARD_H
#define CLIPBOARD_H

#include "../include/ui.h"
#include <stdio.h>

/**
 * @brief Copie la sélection courante dans le presse-papier système.
 * @param focus[in] panneau actif (CODE, VARS ou RESULTS).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param sel_start[in] index de début de sélection.
 * @param sel_end[in] index de fin de sélection.
 * @details Utilise xclip sous Linux, pbcopy sous macOS. Sans effet si aucun
 *         des deux n'est installé. La sélection est extraite du panneau
 *         correspondant selon focus.
 */
void copy_selection_to_clipboard(FocusPanel focus, App* app, int sel_start, int sel_end);

/**
 * @brief Gère une touche de raccourci presse-papier (Ctrl+C, 1, 2, 3, Échap).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param key[in] touche pressée.
 * @param cfg[in] configuration (non NULL).
 * @details Traite les touches de copie/panneau. Aucune valeur de retour.
 */
void handle_clipboard(App* app, int key, const Config* cfg);

/**
 * @brief Formate une variable en une ligne pour le presse-papier.
 * @param clip[in,out] flux de sortie (non NULL, peut être un fichier temporaire en test).
 * @param app[in] contexte d'exécution (non NULL).
 * @param var_ptr[in] variable à formater (non NULL).
 * @details Gère scalaire, tableau (1D/2D) et enregistrement. Exposé pour que
 *         les tests unitaires puissent capturer le texte sur un fichier temporaire.
 */
void clipboard_format_var(FILE* clip, const App* app, const Var* var_ptr);

#endif
