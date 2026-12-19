/**
 * @file vm_io.h
 * @brief Entrées/sorties de la machine virtuelle
 * @details Affichage (Afficher/Écrire), saisie (Lire), injection read_line.
 */
#ifndef VM_IO_H
#define VM_IO_H

#include "app.h"

/**
 * @brief Écrit une ligne dans le buffer de résultats (UI) ou sur output_fp (batch).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param str[in] chaîne à ajouter (non NULL).
 * @details En mode interactif, la ligne s'accumule dans app->results (limite 4096,
 *         troncation comptée une seule fois via results_truncated). En mode batch,
 *         si output_fp est non-NULL, la ligne y est écrite immédiatement et
 *         results[] n'est pas utilisé (pas de limite de taille).
 */
void append_result(App* app, const char* str);

/**
 * @brief Évalue la vérité d'une valeur de condition.
 * @param app[in,out] contexte d'exécution (non NULL, lié au logger).
 * @param cond_val[in] valeur à tester (bool, int ou double acceptés).
 * @return 1 si vrai, 0 si faux.
 * @details Les chaînes et autres types comptent une erreur et retournent 0.
 *         Les booléens, entiers et réels sont interprétés selon leur valeur.
 */
int value_truth(App* app, Value cond_val);

/**
 * @brief Exécute l'instruction Lire (saisie utilisateur).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param stmt[in] instruction ST_INPUT à exécuter (non NULL).
 * @details Résout la cible (scalaire, élément d'index ou champ d'enregistrement),
 *         appelle le read_line injecté (UI) ou lit sur stdin (batch/tests),
 *         puis parse la ligne lue selon le type cible. En cas d'EOF, la variable
 *         conserve sa valeur et une erreur peut être comptée selon le contexte.
 */
void step_input(App* app, Stmt* stmt);

/**
 * @brief Affecte une valeur à un slot avec contrôle de type (conversions sans perte uniquement).
 * @param app[in,out] contexte d'exécution (non NULL, lié au logger).
 * @param target_name[in] nom de la cible (pour les messages d'erreur, non NULL).
 * @param slot[in,out] slot de destination (non NULL).
 * @param declared[in] type déclaré de la destination.
 * @param val[in] valeur à affecter.
 * @return 1 si l'affectation a eu lieu, 0 sinon (erreur comptée et journalisée).
 * @details Conversions autorisées : entier → réel (toujours), réel intégral dans
 *         [INT_MIN, INT_MAX] → entier. Toute autre combinaison compte une erreur
 *         et laisse la destination inchangée.
 */
int assign_to_value(App* app, const char* target_name, Value* slot, VType declared, Value val);

/**
 * @brief Variante d'affectation pour une variable déjà trouvée.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param var_ptr[in,out] pointeur vers la Variable cible (non NULL).
 * @param val[in] valeur à affecter.
 * @return 1 si l'affectation a eu lieu, 0 sinon (erreur comptée et journalisée).
 * @details Utilise le type déclaré de var_ptr pour valider la conversion.
 */
int assign_value(App* app, Var* var_ptr, Value val);

/**
 * @brief Retourne le nom lisible d'un type (pour les messages d'erreur).
 * @param type[in] type VType à nommer.
 * @return chaîne statique décrivant le type (ex: "entier", "réel", "chaîne", "booléen").
 */
const char* type_name(VType type);

#endif /* VM_IO_H */
