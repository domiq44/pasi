/**
 * @file vm_vars.h
 * @brief Gestion des variables de la machine virtuelle
 * @details Déclarations pour recherche, création, suppression de variables,
 * tableaux et enregistrements. Protège l'invariant des frames (locaux vs globaux).
 */
#ifndef VM_VARS_H
#define VM_VARS_H

#include "app.h"

/* Recherche dans la tranche lexicale courante (frame innermost ou globals). */
Var* find_var(App* app, const char* name);

/* Crée ou réutilise une variable scalaire dans la tranche locale.
 * Écraser un array/record le convertit en scalaire. */
Var* add_var(App* app, const char* name, VType type);

/* Crée ou réutilise un tableau 1D/2D dans la tranche locale.
 * dim2 = 0 pour 1D. Même forme (type + dimensions) préserve les éléments. */
Var* add_array_var(App* app, const char* name, VType type, int dim1, int dim2);

/* Crée ou réutilise un enregistrement dans la tranche locale.
 * Même type préserve les valeurs des champs. */
Var* add_record_var(App* app, const char* name, int record_type);

/* Libère tous les tableaux/enregistrements (appelé par reset_exec). */
void app_release_arrays(App* app);

/* Résout "name[index]" vers son slot élément (compte une erreur si invalide). */
Value* resolve_array_slot(App* app, const char* target, Var** out_var);

/* Résout "name.field" vers son slot champ (compte une erreur si invalide). */
Value* resolve_field_slot(App* app, const char* target, Var** out_var);

/* Trouve une routine par son nom. */
int vm_find_routine(const App* app, const char* name);

/* Exécute un ST_DECL pré-parsé (parser_decl.c) : résolution du type
 * élémentaire puis création des variables/tableaux/enregistrements nommés.
 * Toute erreur est comptée (et journalisée) sans arrêt ; le pc n'est pas
 * touché ici, step_one l'avance. */
void exec_decl_stmt(App* app, Stmt* stmt);

/* Copie text[begin, end) trimé dans out (tronqué si besoin). */
void trimmed_slice(const char* text, size_t begin, size_t end, char* out, size_t out_size);

/* Vérifie si trimmed est un identifiant valide (premier char alpha/_/UTF-8). */
int trimmed_is_identifier(const char* trimmed);

/* Copie heap des champs d'un enregistrement (Values simples, pas de pointeurs owned). */
Value* copy_record_elems(const Value* elems, int count);

#endif /* VM_VARS_H */
