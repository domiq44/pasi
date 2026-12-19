/**
 * @file vm_call.h
 * @brief Types et fonctions pour l'exécution d'appels de routines
 * @details Définition de CallArg et déclarations pour parse/évaluation
 * d'arguments d'appel, exécution de routines, et gestion frames.
 */
#ifndef VM_CALL_H
#define VM_CALL_H

#include "app.h"

/**
 * @brief Un argument d'appel évalué : soit une valeur scalaire, soit une copie d'enregistrement.
 * @details rec_elems est alloué sur le heap par le caller et libéré par vm_free_call_args.
 */
typedef struct
{
  int is_record;    /**< 1 si c'est un enregistrement (rec_elems valide), 0 sinon. */
  Value scalar;     /**< Valeur scalaire (invalide si is_record). */
  Value* rec_elems; /**< Tableau heap des champs d'enregistrement (invalide si !is_record). */
  int rec_len;      /**< Nombre de champs (valide si is_record). */
  int rec_type;     /**< Type d'enregistrement (valide si is_record). */
} CallArg;

/**
 * @brief Dépose le frame d'appel innermost.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @details Les slots (params + locaux) du frame sont libérés et nvars revient
 *         à la base du frame. Les globaux ne sont pas touchés.
 */
void pop_frame(App* app);

/**
 * @brief Dépose le frame courant et reprend l'instruction de l'appelant.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @details Restaure le pc de l'appelant et décrémente nframes.
 */
void finish_frame_return(App* app);

/**
 * @brief Vide la valeur de retour d'enregistrement (heap).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @details Libère app->record_retval s'il est alloué et le remet à NULL.
 */
void clear_record_retval(App* app);

/**
 * @brief Définit le registre de retour par défaut (fallthrough sans Retourner).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param routine[in] routine courante (non NULL).
 * @details Zéro dans le type de retour déclaré, champs à zéro pour un retour
 *         d'enregistrement.
 */
void set_default_retval(App* app, const Routine* routine);

/**
 * @brief Vérifie si une conversion scalaire est sans perte (types déclarés).
 * @param declared[in] type cible déclaré.
 * @param val[in] valeur à tester.
 * @return 1 si la conversion est autorisée (entier→réel, réel intégral→entier), 0 sinon.
 * @details Factorisé pour que la validation d'arguments puisse vérifier les
 *         arguments avant de pousser un frame.
 */
int scalar_type_compatible(VType declared, Value val);

/**
 * @brief Analyse "nom(arg, ...)" depuis du texte.
 * @param app[in,out] contexte d'exécution (non NULL, lié au logger).
 * @param text[in] texte contenant l'appel (non NULL).
 * @param name_out[out] tampon pour le nom de la routine (non NULL).
 * @param name_size[in] taille du tampon name_out.
 * @param args[out] tableau des arguments évalués (alloué par l'appelant).
 * @param nargs_out[out] reçoit le nombre d'arguments évalués.
 * @param whole_out[out] reçoit 1 si l'appel complet est valide, 0 sinon.
 * @return 1 si l'analyse a réussi, 0 si la liste parenthésée est malformée
 *         ou dépasse MAX_ROUTINE_PARAMS (les copies déjà faites restent en place).
 * @details Extrait le nom de la routine et évalue chaque argument de premier
 *         niveau (conscient des chaînes et des parenthèses/crochets imbriqués).
 */
int parse_call_args(App* app, const char* text, char* name_out, size_t name_size, CallArg* args,
                    int* nargs_out, int* whole_out);

/**
 * @brief Libère les copies heap réalisées par parse_call_args / eval_call_arg_string.
 * @param args[in,out] tableau des arguments (non NULL).
 * @param nargs[in] nombre d'arguments dans le tableau.
 */
void vm_free_call_args(CallArg* args, int nargs);

/**
 * @brief Point d'entrée public pour exécuter un appel de routine.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param name[in] nom de la routine à appeler (non NULL).
 * @param args[in] tableau des arguments évalués (non NULL si nargs > 0).
 * @param nargs[in] nombre d'arguments.
 * @return 1 en cas de succès, 0 en cas d'erreur d'appel comptée.
 * @details Valide les arguments, pousse un frame, exécute le corps via une
 *         boucle step_one(), dépose les frames et restaure le pc. Utilisé par
 *         ST_CALL (procédure) et par l'évaluation d'expressions (fonction).
 */
int vm_execute_call(App* app, const char* name, CallArg* args, int nargs);

#endif /* VM_CALL_H */
