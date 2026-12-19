/**
 * @file vm_io.h
 * @brief Entrées/sorties de la machine virtuelle
 * @details Affichage (Afficher/Écrire), saisie (Lire), injection read_line.
 */
#ifndef VM_IO_H
#define VM_IO_H

#include "app.h"

/* Écrit une ligne dans le buffer de résultats (UI) ou directement sur
 * output_fp (mode batch streaming). Comptabilise une troncature une seule fois. */
void append_result(App* app, const char* str);

/* Évalue la vérité d'une valeur de condition (bool, int, double acceptés). */
int value_truth(App* app, Value cond_val);

/* Exécute l'instruction Lire : résout la cible (scalaire/index/champ),
 * appelle read_line injecté ou stdin, parse selon le type cible. */
void step_input(App* app, Stmt* stmt);

/* Affecte val à un slot déclaré en n'autorisant que les conversions sans perte :
 * int->double promotion, double entier dans [INT_MIN,INT_MAX]->int.
 * Retourne 1 si l'affectation a eu lieu. */
int assign_to_value(App* app, const char* target_name, Value* slot, VType declared, Value val);

/* Variante pour variable déjà trouvée. */
int assign_value(App* app, Var* var_ptr, Value val);

/* Nom lisible d'un type (pour messages d'erreur). */
const char* type_name(VType type);

#endif /* VM_IO_H */
