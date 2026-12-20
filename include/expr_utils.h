#ifndef EXPR_UTILS_H
#define EXPR_UTILS_H

#include "app.h"

/**
 * @file expr_utils.h
 * @brief Utilitaires partagés de l'évaluateur d'expressions
 * @details Définit le parseur d'expressions (ExprParser), les constructeurs
 * de valeurs (make_*), les opérations arithmétiques vérifiées (checked_int),
 * les helpers de vérité booléenne (logic_truth) et le diagnostic de type
 * (type_error). Aucun effet de bord sur l'UI.
 */

/**
 * @brief État du parseur d'expressions récursif-descendant.
 *
 * ptr : curseur de lecture dans la chaîne source (non NULL).
 * skipping : indique si le parseur est en mode saut (lecture sans effet).
 * depth : profondeur de récursion courante, bornée par MAX_PARSE_DEPTH.
 */
typedef struct
{
  const char* ptr;
  int skipping;
  int depth;
} ExprParser;

enum
{
  MAX_PARSE_DEPTH = 128,
};

/**
 * @brief Avance ptr au-delà des espaces blancs (espaces, tabulations).
 * @param parser[in,out] parseur d'expressions (non NULL).
 */
void skipws(ExprParser* parser);

/**
 * @brief Construit une Value de type V_INT.
 * @param value valeur entière à encapsuler.
 * @return Value initialisée, type V_INT, membre i = value.
 */
Value make_int(int value);

/**
 * @brief Construit une Value de type V_DOUBLE.
 * @param value valeur réelle à encapsuler.
 * @return Value initialisée, type V_DOUBLE, membre d = value.
 */
Value make_dbl(double value);

/**
 * @brief Construit une Value de type V_STR à partir d'une chaîne.
 * @param parser[in,out] parseur d'expressions (non NULL).
 * @param app[in,out] contexte d'exécution (non NULL, utilisé pour l'allocation si besoin).
 * @param str chaîne source à copier (non NULL).
 * @return Value initialisée, type V_STR, membre s contenant la copie de str.
 */
Value make_str(ExprParser* parser, App* app, const char* str);

/**
 * @brief Construit une Value de type V_BOOL.
 * @param value 1 pour vrai, 0 pour faux.
 * @return Value initialisée, type V_BOOL, membre b = value.
 */
Value make_bool(int value);

/**
 * @brief Construit une Value neutre (zéro) du type demandé.
 * @param parser[in,out] parseur d'expressions (non NULL).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param type type visé (V_INT, V_DOUBLE, V_STR ou V_BOOL).
 * @return Value initialisée à zéro du type donné (0, 0.0, "" ou Faux).
 */
Value make_zero(ExprParser* parser, App* app, VType type);

/**
 * @brief Indique si une valeur est numériquement interprétable.
 * @param value valeur à tester.
 * @return 1 si le type est V_INT ou V_DOUBLE, 0 sinon.
 */
int is_numeric(Value value);

/**
 * @brief Convertit une valeur en double (0.0 si non numérique).
 * @param value valeur à convertir.
 * @return représentation double de la valeur.
 */
double as_double(Value value);

/**
 * @brief Calcule une opération arithmétique entière avec vérification de débordement.
 * @param parser[in,out] parseur d'expressions (non NULL, pour le contexte d'erreur).
 * @param app[in,out] contexte d'exécution (non NULL, pour journaliser l'erreur).
 * @param result résultat brut calculé en 64 bits signé.
 * @param operation nom de l'opération (pour le message d'erreur, non NULL).
 * @return Value de type V_INT si aucun débordement, sinon Value V_INT à 0 avec
 *         une erreur comptée et journalisée (jamais d'UB signé).
 */
Value checked_int(const ExprParser* parser, App* app, long long result, const char* operation);

/**
 * @brief Évalue la vérité d'une valeur pour une condition.
 * @param parser[in,out] parseur d'expressions (non NULL).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param value valeur à tester.
 * @param operation nom de l'opération (pour le message d'erreur, non NULL).
 * @return 1 si vrai, 0 si faux ; compte une erreur et journalise si le type n'est
 *         pas accepté (chaîne ou autre), retourne alors 0.
 */
int logic_truth(const ExprParser* parser, App* app, Value value, const char* operation);

/**
 * @brief Consomme un mot-clé à la position courante du parseur.
 * @param parser[in,out] parseur d'expressions (non NULL).
 * @param keyword mot-clé attendu (non NULL, comparé sans casse).
 * @return 1 si le mot-clé est trouvé et consommé (ptr avancé), 0 sinon (ptr inchangé).
 */
int consume_keyword(ExprParser* parser, const char* keyword);

/**
 * @brief Journalise une erreur de type via le logger lié à l'app.
 * @param parser[in,out] parseur d'expressions (non NULL, peut être NULL si seul le contexte
 * d'erreur suffit).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @param message message d'erreur descriptif (non NULL).
 */
void type_error(const ExprParser* parser, App* app, const char* message);

/**
 * @brief Indique si un caractère peut faire partie d'un identifiant.
 * @param character caractère à tester.
 * @return 1 si lettre (y compris accentuée/UTF-8), chiffre ou '_', 0 sinon.
 */
int is_ident_char(char character);

#endif
