/**
 * @file test_vm_routines.c
 * @brief Tests unitaires pour l'exécution des routines (vm_routines.c / vm_call.h)
 * @details Couvre fonctions, procédures, appels, récursion, paramètres, retour
 */
#include "support/test_common.h"

static void run_program(const char* src)
{
  parse_program(&app, src);
  reset_exec(&app);
  while (app.running)
    step_one(&app);
}

/**
 * @brief Vérifie que le corps d'une Fonction ne s'exécute pas à sa définition
 * @details Le flot principal saute le corps : x reste à 1 (le x <- 99 du
 * corps n'est pas exécuté), aucune erreur, seul l'Afficher principal sort.
 */
static void test_vm_function_definition_skipped_not_executed(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : entier\n"
                    "Fonction foo(a : entier) : entier\nx <- 99\nRetourner a + 1\n"
                    "FinFonction\nBegin\nx <- 1\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* var_ptr = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (var_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(1, var_ptr->val.i);
  TEST_ASSERT_EQUAL_STRING("1\n", app.results);
}

/**
 * @brief Vérifie que le corps d'une Procedure ne s'exécute pas à sa définition
 * @details Même contrat que pour Fonction : ni l'Afficher ni l'affectation
 * du corps ne s'exécutent dans le flot principal, aucune erreur.
 */
static void test_vm_procedure_definition_skipped_not_executed(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : entier\n"
                    "Procedure foo(a : entier)\nAfficher a\nx <- 99\n"
                    "FinProcedure\nBegin\nx <- 1\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* var_ptr = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (var_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(1, var_ptr->val.i);
  TEST_ASSERT_EQUAL_STRING("1\n", app.results);
}

/**
 * @brief Vérifie que Retourner hors fonction et un appel indéfini sont comptés
 * @details Hors de toute fonction, "Retourner x" compte une erreur, et un
 * appel nu "foo(x)" vers une routine indéfinie en compte une autre ;
 * l'exécution des instructions supportées voisines n'est pas perturbée
 * (x reste 3).
 */
static void test_vm_return_and_call_statement_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : entier\nBegin\nx <- 3\nRetourner x\n"
                    "foo(x)\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(2, app.error_count);
  int found_return = strstr(app_stored_error_message(&app, 0), "return statement") != NULL;
  int found_call = strstr(app_stored_error_message(&app, 1), "undefined routine") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_return);
  TEST_ASSERT_EQUAL_INT(1, found_call);
  Var* var_ptr = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (var_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(3, var_ptr->val.i);
}

/**
 * @brief Vérifie les appels de fonction en affectation, Afficher et imbriqués
 * @details carre utilisé dans une affectation, directement dans Afficher
 * et en argument d'appels imbriqués : 16, 25 et
 * carre(carre(carre(2))) = 256 (2 -> 4 -> 16 -> 256).
 */
static void test_vm_function_call_in_assign_and_print(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction carre(a : entier) : entier\n"
                    "Retourner a * a\nFinFonction\nVariable r : entier\nBegin\n"
                    "r <- carre(4)\nAfficher r\nAfficher carre(5)\n"
                    "Afficher carre(carre(carre(2)))\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("16\n25\n256\n", app.results);
}

/**
 * @brief Vérifie la récursion d'une fonction
 * @details factorielle récursive : fact(6) = 720 et cas de base fact(0) = 1,
 * chaque appel ayant sa propre frame de paramètres.
 */
static void test_vm_function_recursion_factorial(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction fact(n : entier) : entier\n"
                    "Si n <= 1 Alors\nRetourner 1\nFinSi\n"
                    "Retourner n * fact(n - 1)\nFinFonction\nVariable r : entier\nBegin\n"
                    "r <- fact(6)\nAfficher r\nAfficher fact(0)\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("720\n1\n", app.results);
}

/**
 * @brief Vérifie l'appel nu d'une procédure avec boucle dans le corps
 * @details compteur(3) affiche 1, 2, 3 : la boucle Pour interne à la
 * procédure (variable de boucle locale à la frame) fonctionne.
 */
static void test_vm_procedure_bare_call_with_loop(void)
{
  // Given
  const char* src = "Algorithm Test\nProcedure compteur(n : entier)\n"
                    "Pour i de 1 a n\nAfficher i\nFinPour\nFinProcedure\nBegin\n"
                    "compteur(3)\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("1\n2\n3\n", app.results);
}

/**
 * @brief Vérifie l'appel de fonction en condition de Si
 * @details Une Fonction booleen utilisée comme condition des deux branches :
 * majeur(20) donne acces, majeur(12) donne refus.
 */
static void test_vm_function_call_in_condition(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction majeur(a : entier) : booleen\n"
                    "Retourner a >= 18\nFinFonction\nBegin\n"
                    "Si majeur(20) Alors\nAfficher \"acces\"\nSinon\nAfficher \"refus\"\nFinSi\n"
                    "Si majeur(12) Alors\nAfficher \"acces\"\nSinon\nAfficher \"refus\"\nFinSi\n"
                    "End\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("acces\nrefus\n", app.results);
}

/**
 * @brief Vérifie la portée locale : une variable locale masque la globale
 * @details La déclaration locale indentée (espaces en tête, comme dans les
 * corps de routines des exemples) crée un slot de frame : la globale x
 * reste à 1 après l'appel alors que le retour vaut 15. Non-régression du
 * parsing de ST_DECL avec indentations.
 */
static void test_vm_local_variable_shadows_global_indented_decl(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x, y : entier\n"
                    "Fonction f(a : entier) : entier\n"
                    "    Variable x : entier\n"
                    "x <- a + 10\nRetourner x\nFinFonction\nBegin\n"
                    "x <- 1\ny <- f(5)\nAfficher x\nAfficher y\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("1\n15\n", app.results);
}

/**
 * @brief Vérifie qu'un Retourner avec valeur en procédure est compté
 * @details Une Procedure ne retourne rien : "Retourner a" dans son corps
 * compte une erreur à l'appel, l'exécution principale continue.
 */
static void test_vm_procedure_return_with_value_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nProcedure pr(a : entier)\nRetourner a\n"
                    "FinProcedure\nBegin\npr(4)\nAfficher 9\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "procedure return with a value") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("9\n", app.results);
}

/**
 * @brief Vérifie la valeur par défaut sans Retourner (chute en fin de corps)
 * @details Une Fonction qui atteint FinFonction sans Retourner rend la
 * valeur par défaut de son type de retour (0), sans erreur.
 */
static void test_vm_function_fallthrough_returns_default(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Variable b : entier\nb <- a + 1\nFinFonction\nVariable r : entier\nBegin\n"
                    "r <- f(4)\nAfficher r\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie qu'un appel court-circuité n'est pas exécuté
 * @details "Vrai ou f(0) = 99" : le membre droit est parsé mais pas
 * exécuté (court-circuit) ; f poserait x <- 99, or x reste à 1.
 */
static void test_vm_skipped_short_circuit_call_not_executed(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\nx <- 99\n"
                    "Retourner a\nFinFonction\nVariable x : entier\nBegin\nx <- 1\n"
                    "Si Vrai ou f(0) = 99 Alors\nAfficher \"oui\"\nFinSi\n"
                    "Afficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("oui\n1\n", app.results);
}

/**
 * @brief Vérifie que la profondeur d'appel maximale est comptée et bornée
 * @details Une récursion infinie atteint MAX_CALL_DEPTH : une erreur
 * comptée, l'appel dégradé rend 0 et le programme se termine (pas de
 * dépassement de pile ni de boucle infinie).
 */
static void test_vm_call_depth_exceeded_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction boucle(n : entier) : entier\n"
                    "Retourner boucle(n + 1)\nFinFonction\nVariable r : entier\nBegin\n"
                    "r <- boucle(0)\nAfficher r\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "call depth exceeded") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie qu'un retour scalaire d'une fonction enregistrement est compté
 * @details Une Fonction retournant un Point ne peut rendre qu'une variable
 * enregistrement de ce type : "Retourner 5" compte une erreur et le
 * résultat dégradé est un Point à zéro.
 */
static void test_vm_bad_record_return_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nFonction bad() : Point\nRetourner 5\nFinFonction\n"
                    "Variable b : Point\nBegin\nb <- bad()\nAfficher b.x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "record return requires") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie qu'un argument enregistrement vers un paramètre scalaire est compté
 * @details Passer une variable Point à un paramètre entier : mismatch
 * compté en validation d'appel, le corps n'est pas exécuté.
 */
static void test_vm_record_argument_to_scalar_param_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nFonction f(a : entier) : entier\nRetourner a\n"
                    "FinFonction\nVariable p : Point\nVariable r : entier\nBegin\n"
                    "r <- f(p)\nAfficher r\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "argument 1 type mismatch") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie qu'un réel entier est accepté pour un paramètre entier
 * @details f(2.0) pour un paramètre entier : conversion sans perte, le
 * corps s'exécute et rend 4 sans erreur (même règle qu'aux affectations).
 */
static void test_vm_integral_double_call_argument_ok(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Retourner a * 2\nFinFonction\nVariable r : entier\nBegin\n"
                    "r <- f(2.0)\nAfficher r\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("4\n", app.results);
}

/**
 * @brief Vérifie qu'un appel nu malformé est compté
 * @details "foo(" sans parenthèse fermante en instruction : une erreur
 * comptée, l'exécution se poursuit avec les instructions suivantes.
 */
static void test_vm_malformed_bare_call_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nfoo(\nAfficher 1\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "malformed procedure call") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("1\n", app.results);
}

/**
 * @brief Vérifie les arguments chaîne d'un appel nu avec ponctuation interne
 * @details Virgule, parenthèse et guillemet échappé dans les chaînes
 * d'arguments d'une procédure : le découpage reste conscient des chaînes.
 */
static void test_vm_procedure_string_arguments_with_punctuation(void)
{
  // Given
  const char* src = "Algorithm Test\nProcedure pr(s : chaine)\nAfficher s\nFinProcedure\n"
                    "Begin\npr(\"a,b)c\")\npr(\"a\\\"b\")\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("a,b)c\na\"b\n", app.results);
}

/**
 * @brief Vérifie que trop d'arguments à un appel nu sont comptés
 * @details 17 arguments dépassent MAX_ROUTINE_PARAMS côté découpage
 * d'appel en instruction : une erreur comptée, la procédure n'est pas
 * appelée, le flot principal continue.
 */
static void test_vm_bare_call_too_many_arguments_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nProcedure pr(a : entier)\nAfficher a\nFinProcedure\n"
                    "Begin\npr(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17)\n"
                    "Afficher 9\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too many arguments in call") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("9\n", app.results);
}

/**
 * @brief Vérifie les cibles de champ invalides en affectation
 * @details Champ sur une variable scalaire puis cible "p." sans nom de
 * champ : deux erreurs comptées distinctes, les valeurs restent intactes.
 */
static void test_vm_invalid_field_assignment_targets_counted(void)
{
  // Given
  const char* scalar_src = "Algorithm Test\nVariable x : entier\nBegin\nx <- 7\n"
                           "x.y <- 3\nAfficher x\nEnd\n";

  // When
  run_program(scalar_src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found_scalar = strstr(app_stored_error_message(&app, 0), "not a record") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_scalar);
  TEST_ASSERT_EQUAL_STRING("7\n", app.results);

  // Given
  const char* malformed_src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                              "FinEnregistrement\nVariable p : Point\nBegin\n"
                              "p. <- 3\nAfficher p.x\nEnd\n";

  // When
  run_program(malformed_src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found_malformed = strstr(app_stored_error_message(&app, 0), "malformed field target") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_malformed);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie qu'un appel avec la table des variables pleine est compté
 * @details 256 variables globales déclarées : pousser la frame d'un appel
 * (1 paramètre) dépasserait MAX_VARS, l'appel compte une erreur et rend 0
 * sans créer le paramètre.
 */
static void test_vm_call_with_full_variable_table_counted(void)
{
  // Given
  static char src[8192];
  int offset = snprintf(src, sizeof(src),
                        "Algorithm Test\nFonction f(a : entier) : entier\nRetourner a\n"
                        "FinFonction\nVariable r : entier\n");
  for (int var_idx = 0; var_idx < 255; var_idx++)
  {
    snprintf(src + offset, sizeof(src) - (size_t) offset, "Variable v%d : entier\n", var_idx);
    offset += (int) strlen(src + offset);
  }
  snprintf(src + offset, sizeof(src) - (size_t) offset, "Begin\nr <- f(1)\nAfficher r\nEnd\n");

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too many variables in call") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie que la profondeur de récursion est bornée pour les procédures aussi
 */
static void test_vm_procedure_recursion_depth_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nProcedure p(n : entier)\n"
                    "Si n > 0 Alors\n  p(n - 1)\nFinSi\nFinProcedure\nBegin\np(2000)\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "call depth exceeded") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'un appel de fonction dans une expression complexifie la frame
 */
static void test_vm_function_call_nested_in_expression(void)
{
  // Given
  const char* src =
      "Algorithm Test\nFonction f(a : entier) : entier\nRetourner a + 1\nFinFonction\n"
      "Fonction g(a : entier) : entier\nRetourner a * 2\nFinFonction\n"
      "Variable r : entier\nBegin\nr <- f(3) + g(4)\nAfficher r\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("12\n", app.results);
}

/**
 * @brief Vérifie la portée des paramètres : modification locale ne fuit pas
 */
static void test_vm_parameter_scope_isolation(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable x : entier\n"
      "Fonction f(x : entier) : entier\nx <- x + 10\nRetourner x\nFinFonction\nBegin\n"
      "x <- 5\nAfficher f(1)\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("11\n5\n", app.results);
}

/**
 * @brief Vérifie qu'une fonction sans paramètre s'appelle correctement
 */
static void test_vm_function_no_params(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction get42() : entier\nRetourner 42\nFinFonction\n"
                    "Variable r : entier\nBegin\nr <- get42()\nAfficher r\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("42\n", app.results);
}

/**
 * @brief Vérifie qu'une procédure sans paramètre s'appelle correctement
 */
static void test_vm_procedure_no_params(void)
{
  // Given
  const char* src = "Algorithm Test\nProcedure hello()\nAfficher \"bonjour\"\nFinProcedure\nBegin\n"
                    "hello()\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("bonjour\n", app.results);
}

TEST_GROUP(vm_routines_tests);

TEST_SETUP(vm_routines_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(vm_routines_tests)
{
}

TEST(vm_routines_tests, test_vm_function_definition_skipped_not_executed)
{
  test_vm_function_definition_skipped_not_executed();
}

TEST(vm_routines_tests, test_vm_procedure_definition_skipped_not_executed)
{
  test_vm_procedure_definition_skipped_not_executed();
}

TEST(vm_routines_tests, test_vm_return_and_call_statement_counted)
{
  test_vm_return_and_call_statement_counted();
}

TEST(vm_routines_tests, test_vm_function_call_in_assign_and_print)
{
  test_vm_function_call_in_assign_and_print();
}

TEST(vm_routines_tests, test_vm_function_recursion_factorial)
{
  test_vm_function_recursion_factorial();
}

TEST(vm_routines_tests, test_vm_procedure_bare_call_with_loop)
{
  test_vm_procedure_bare_call_with_loop();
}

TEST(vm_routines_tests, test_vm_function_call_in_condition)
{
  test_vm_function_call_in_condition();
}

TEST(vm_routines_tests, test_vm_local_variable_shadows_global_indented_decl)
{
  test_vm_local_variable_shadows_global_indented_decl();
}

TEST(vm_routines_tests, test_vm_procedure_return_with_value_counted)
{
  test_vm_procedure_return_with_value_counted();
}

TEST(vm_routines_tests, test_vm_function_fallthrough_returns_default)
{
  test_vm_function_fallthrough_returns_default();
}

TEST(vm_routines_tests, test_vm_skipped_short_circuit_call_not_executed)
{
  test_vm_skipped_short_circuit_call_not_executed();
}

TEST(vm_routines_tests, test_vm_call_depth_exceeded_counted)
{
  test_vm_call_depth_exceeded_counted();
}

TEST(vm_routines_tests, test_vm_bad_record_return_counted)
{
  test_vm_bad_record_return_counted();
}

TEST(vm_routines_tests, test_vm_record_argument_to_scalar_param_counted)
{
  test_vm_record_argument_to_scalar_param_counted();
}

TEST(vm_routines_tests, test_vm_integral_double_call_argument_ok)
{
  test_vm_integral_double_call_argument_ok();
}

TEST(vm_routines_tests, test_vm_malformed_bare_call_counted)
{
  test_vm_malformed_bare_call_counted();
}

TEST(vm_routines_tests, test_vm_procedure_string_arguments_with_punctuation)
{
  test_vm_procedure_string_arguments_with_punctuation();
}

TEST(vm_routines_tests, test_vm_bare_call_too_many_arguments_counted)
{
  test_vm_bare_call_too_many_arguments_counted();
}

TEST(vm_routines_tests, test_vm_invalid_field_assignment_targets_counted)
{
  test_vm_invalid_field_assignment_targets_counted();
}

TEST(vm_routines_tests, test_vm_call_with_full_variable_table_counted)
{
  test_vm_call_with_full_variable_table_counted();
}

TEST(vm_routines_tests, test_vm_procedure_recursion_depth_counted)
{
  test_vm_procedure_recursion_depth_counted();
}

TEST(vm_routines_tests, test_vm_function_call_nested_in_expression)
{
  test_vm_function_call_nested_in_expression();
}

TEST(vm_routines_tests, test_vm_parameter_scope_isolation)
{
  test_vm_parameter_scope_isolation();
}

TEST(vm_routines_tests, test_vm_function_no_params)
{
  test_vm_function_no_params();
}

TEST(vm_routines_tests, test_vm_procedure_no_params)
{
  test_vm_procedure_no_params();
}

TEST_GROUP_RUNNER(vm_routines_tests)
{
  RUN_TEST_CASE(vm_routines_tests, test_vm_function_definition_skipped_not_executed);
  RUN_TEST_CASE(vm_routines_tests, test_vm_procedure_definition_skipped_not_executed);
  RUN_TEST_CASE(vm_routines_tests, test_vm_return_and_call_statement_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_function_call_in_assign_and_print);
  RUN_TEST_CASE(vm_routines_tests, test_vm_function_recursion_factorial);
  RUN_TEST_CASE(vm_routines_tests, test_vm_procedure_bare_call_with_loop);
  RUN_TEST_CASE(vm_routines_tests, test_vm_function_call_in_condition);
  RUN_TEST_CASE(vm_routines_tests, test_vm_local_variable_shadows_global_indented_decl);
  RUN_TEST_CASE(vm_routines_tests, test_vm_procedure_return_with_value_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_function_fallthrough_returns_default);
  RUN_TEST_CASE(vm_routines_tests, test_vm_skipped_short_circuit_call_not_executed);
  RUN_TEST_CASE(vm_routines_tests, test_vm_call_depth_exceeded_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_bad_record_return_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_record_argument_to_scalar_param_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_integral_double_call_argument_ok);
  RUN_TEST_CASE(vm_routines_tests, test_vm_malformed_bare_call_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_procedure_string_arguments_with_punctuation);
  RUN_TEST_CASE(vm_routines_tests, test_vm_bare_call_too_many_arguments_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_invalid_field_assignment_targets_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_call_with_full_variable_table_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_procedure_recursion_depth_counted);
  RUN_TEST_CASE(vm_routines_tests, test_vm_function_call_nested_in_expression);
  RUN_TEST_CASE(vm_routines_tests, test_vm_parameter_scope_isolation);
  RUN_TEST_CASE(vm_routines_tests, test_vm_function_no_params);
  RUN_TEST_CASE(vm_routines_tests, test_vm_procedure_no_params);
}
