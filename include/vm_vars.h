/**
 * @file vm_vars.h
 * @brief Gestion des variables de la machine virtuelle
 * @details Déclarations pour recherche, création, suppression de variables,
 * tableaux et enregistrements. Protège l'invariant des frames (locaux vs globaux).
 */
#ifndef VM_VARS_H
#define VM_VARS_H

#include "app.h"

/**
 * @brief Recherche une variable dans la tranche lexicale courante.
 * @param app[in] contexte d'exécution (non NULL).
 * @param name[in] nom de la variable à chercher (non NULL).
 * @return pointeur vers la Variable trouvée, ou NULL si absente.
 * @details La recherche s'effectue dans le frame d'appel innermost, puis dans
 *         les globaux. Les variables locales d'un frame masquent les globaux
 *         de même nom.
 */
Var* find_var(App* app, const char* name);

/**
 * @brief Crée ou réutilise une variable scalaire dans la tranche locale.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param name[in] nom de la variable (non NULL, max 63 chars).
 * @param type[in] type visé (V_INT, V_DOUBLE, V_STR, V_BOOL).
 * @return pointeur vers la Variable créée/réutilisée, ou NULL si la table est pleine.
 * @details Écraser un array/record existant le convertit en scalaire (les
 *         éléments heap sont libérés). Retourne NULL si MAX_VARS est atteint.
 */
Var* add_var(App* app, const char* name, VType type);

/**
 * @brief Crée ou réutilise un tableau 1D/2D dans la tranche locale.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param name[in] nom du tableau (non NULL).
 * @param type[in] type des éléments (V_INT, V_DOUBLE, V_STR, V_BOOL). Valeur
 *         de repli (V_INT) quand record_type >= 0 (tableau d'enregistrements).
 * @param dim1[in] taille de la première dimension (1..MAX_ARRAY_LEN).
 * @param dim2[in] taille de la seconde dimension (0 pour 1D, 1..MAX_ARRAY_LEN pour 2D).
 * @param record_type[in] index du type d'enregistrement dans App.record_types,
 *         ou -1 pour un tableau de scalaires.
 * @return pointeur vers la Variable créée/réutilisée, ou NULL si la table est pleine.
 * @details Même forme (type + dimensions + record_type) préserve les éléments
 *         existants. dim2 = 0 signifie un tableau 1D. L'allocation est row-major.
 *         Pour un tableau d'enregistrements (record_type >= 0), elems contient
 *         total * record_len valeurs : les champs de l'enregistrement i occupent
 *         les slots [i*record_len .. (i+1)*record_len - 1].
 */
Var* add_array_var(App* app, const char* name, VType type, int dim1, int dim2, int record_type);

/**
 * @brief Crée ou réutilise un enregistrement dans la tranche locale.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param name[in] nom de la variable d'enregistrement (non NULL).
 * @param record_type[in] index du type d'enregistrement dans App.record_types.
 * @return pointeur vers la Variable créée/réutilisée, ou NULL si la table est pleine.
 * @details Même type préserve les valeurs des champs existants. Les champs
 *         sont scalaires uniquement (pas d'enregistrement imbriqué).
 */
Var* add_record_var(App* app, const char* name, int record_type);

/**
 * @brief Libère tous les tableaux et enregistrements (appelé par reset_exec).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @details Parcourt toutes les variables et libère le stockage heap
 *         (elems) des arrays et enregistrements. Les scalaires ne sont pas
 *         touchés. Appelé entre deux exécutions pour éviter les fuites.
 */
void app_release_arrays(App* app);

/**
 * @brief Résout "name[index]" vers son slot d'élément de tableau.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param target[in] chaîne cible de la forme "nom[index]" (non NULL).
 * @param out_var[out] reçoit le pointeur vers la Variable propriétaire (non NULL).
 * @return pointeur vers le Value slot de l'élément, ou NULL si invalide (erreur comptée).
 * @details Compte une erreur et journalise si la variable n'est pas un tableau,
 *         l'indice n'est pas entier, ou l'indice est hors bornes.
 */
Value* resolve_array_slot(App* app, const char* target, Var** out_var);

/**
 * @brief Résout "name[i].field" vers son slot de champ d'enregistrement
 * dans un tableau d'enregistrements.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param target[in] chaîne cible de la forme "nom[index].champ" (non NULL).
 * @param out_var[out] reçoit le pointeur vers la Variable propriétaire (non NULL).
 * @return pointeur vers le Value slot du champ, ou NULL si invalide (erreur comptée).
 * @details Compte une erreur et journalise si la variable n'est pas un tableau
 *         d'enregistrements, l'indice n'est pas entier/hors bornes, ou le
 *         champ est inconnu.
 */
Value* resolve_array_field_slot(App* app, const char* target, Var** out_var);

/**
 * @brief Résout "name.field" vers son slot de champ d'enregistrement.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param target[in] chaîne cible de la forme "nom.champ" (non NULL).
 * @param out_var[out] reçoit le pointeur vers la Variable propriétaire (non NULL).
 * @return pointeur vers le Value slot du champ, ou NULL si invalide (erreur comptée).
 * @details Compte une erreur et journalise si la variable n'est pas un enregistrement,
 *         ou si le champ est inconnu.
 */
Value* resolve_field_slot(App* app, const char* target, Var** out_var);

/**
 * @brief Trouve une routine par son nom.
 * @param app[in] contexte d'exécution (non NULL).
 * @param name[in] nom de la routine (non NULL).
 * @return index dans App.routines, ou -1 si introuvable.
 */
int vm_find_routine(const App* app, const char* name);

/**
 * @brief Exécute un ST_DECL pré-parsé (parser_decl.c).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param stmt[in,out] déclaration pré-parsée à exécuter (non NULL).
 * @details Résout le type élémentaire puis crée les variables/tableaux/
 *         enregistrements nommés. Toute erreur est comptée et journalisée
 *         sans arrêt. Le pc n'est pas touché ici (step_one l'avance).
 */
void exec_decl_stmt(App* app, Stmt* stmt);

/**
 * @brief Copie text[begin, end) trimé dans out (tronqué si besoin).
 * @param text[in] texte source (non NULL).
 * @param begin[in] index de début (inclus).
 * @param end[in] index de fin (exclus).
 * @param out[out] tampon de destination (non NULL).
 * @param out_size[in] taille du tampon de destination.
 * @details Garantit le terminateur null. Ne déborde jamais out_size.
 */
void trimmed_slice(const char* text, size_t begin, size_t end, char* out, size_t out_size);

/**
 * @brief Vérifie si une chaîne trimée est un identifiant valide.
 * @param trimmed[in] chaîne déjà trimée (non NULL).
 * @return 1 si le premier caractère est une lettre (y compris accentuée/UTF-8)
 *         ou '_', 0 sinon.
 */
int trimmed_is_identifier(const char* trimmed);

/**
 * @brief Copie heap des champs d'un enregistrement.
 * @param elems[in] tableau des valeurs de champs (non NULL si count > 0).
 * @param count[in] nombre de champs à copier.
 * @return nouveau tableau alloué sur le heap (à libérer par l'appelant), ou NULL en cas d'échec
 * d'allocation.
 * @details Les champs sont des Value simples (pas de pointeurs owned). Le
 *         caller est responsable de libérer le résultat avec free().
 */
Value* copy_record_elems(const Value* elems, int count);

#endif /* VM_VARS_H */
