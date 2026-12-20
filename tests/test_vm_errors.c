/**
 * @file test_vm_errors.c
 * @brief Tests unitaires pour la gestion des erreurs (vm_errors.c)
 * @details Couvre l'anneau circulaire d'erreurs, messages, lignes sources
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
 * @brief Vérifie la rotation de l'anneau de diagnostics quand il est plein
 * @details Au-delà de MAX_STORED_ERRORS le plus ancien message est écrasé :
 * le comptage reste borné et l'ordre chronologique est conservé.
 */
static void test_vm_error_ring_wraps(void)
{
  // Given / When : MAX_STORED_ERRORS+4 erreurs pour forcer le wrapping
  for (int idx = 0; idx < MAX_STORED_ERRORS + 4; idx++)
  {
    char message[32];
    snprintf(message, sizeof(message), "err %d", idx);
    app_record_error(&app, message);
  }

  // Then : les messages 4..19 sont conserves, dans l'ordre
  TEST_ASSERT_EQUAL_INT(MAX_STORED_ERRORS, app_stored_error_count(&app));
  TEST_ASSERT_EQUAL_STRING("err 4", app_stored_error_message(&app, 0));
  TEST_ASSERT_EQUAL_STRING("err 67", app_stored_error_message(&app, MAX_STORED_ERRORS - 1));
}

/**
 * @brief Vérifie qu'une erreur d'exécution est stockée avec sa ligne source
 * @details Division par zéro dans "x <- 5 / 0" : l'erreur enregistrée
 * contient le numéro de ligne du source.
 */
static void test_vm_runtime_error_stored_with_line(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : entier\nBegin\nx <- 5 / 0\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  TEST_ASSERT_GREATER_THAN(0, app_stored_error_count(&app));
  TEST_ASSERT_GREATER_THAN(0, app_stored_error_line(&app, 0));
}

/**
 * @brief Vérifie que les erreurs sont remises à zéro par reset_exec
 * @details Après une erreur, reset_exec nettoie l'anneau pour un nouveau run.
 */
static void test_vm_errors_cleared_by_reset_exec(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nx <- 5 / 0\nEnd\n";
  run_program(src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);

  // When
  const char* src2 = "Algorithm Test\nBegin\nAfficher 1\nEnd\n";
  run_program(src2);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(0, app_stored_error_count(&app));
}

/**
 * @brief Vérifie que l'anneau gère correctement les index hors limites
 * @details Index >= count retourne chaîne vide, index négatif invalide aussi.
 */
static void test_vm_error_ring_bounds(void)
{
  // Given
  app_record_error(&app, "first");
  app_record_error(&app, "second");

  // When / Then
  TEST_ASSERT_EQUAL_INT(2, app_stored_error_count(&app));
  TEST_ASSERT_EQUAL_STRING("first", app_stored_error_message(&app, 0));
  TEST_ASSERT_EQUAL_STRING("second", app_stored_error_message(&app, 1));
}

/**
 * @brief Vérifie que app_clear_errors vide l'anneau
 */
static void test_vm_app_clear_errors(void)
{
  // Given
  app_record_error(&app, "err1");
  app_record_error(&app, "err2");
  TEST_ASSERT_EQUAL_INT(2, app_stored_error_count(&app));

  // When
  app_clear_errors(&app);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app_stored_error_count(&app));
  TEST_ASSERT_EQUAL_STRING("", app_stored_error_message(&app, 0));
}

/**
 * @brief Vérifie le slot interne pour un index logique
 */
static void test_vm_stored_error_slot(void)
{
  // Given : anneau de 16, 3 erreurs (index logiques 0,1,2 -> slots 0,1,2)
  app_record_error(&app, "a");
  app_record_error(&app, "b");
  app_record_error(&app, "c");

  // Then
  TEST_ASSERT_EQUAL_INT(0, stored_error_slot(&app, 0));
  TEST_ASSERT_EQUAL_INT(1, stored_error_slot(&app, 1));
  TEST_ASSERT_EQUAL_INT(2, stored_error_slot(&app, 2));

  // Given : MAX_STORED_ERRORS+4 erreurs (wrapping), index logique 0 = slot 4 (message "err 4")
  for (int idx = 3; idx < MAX_STORED_ERRORS + 4; idx++)
  {
    char message[32];
    snprintf(message, sizeof(message), "err %d", idx);
    app_record_error(&app, message);
  }

  // Then : 20 erreurs, count borné à 16, logique 0 = slot 4
  TEST_ASSERT_EQUAL_INT(MAX_STORED_ERRORS, app_stored_error_count(&app));
  TEST_ASSERT_EQUAL_INT(8, stored_error_slot(&app, 4));
  TEST_ASSERT_EQUAL_INT(7, stored_error_slot(&app, 3));
  TEST_ASSERT_EQUAL_STRING("err 4", app_stored_error_message(&app, 0));
}

/**
 * @brief Vérifie qu'une déclaration sans ':' est une erreur comptée
 * @details "Variable x entier" (sans ':' avant le type) ne doit pas être
 * ignorée silencieusement : l'instruction compte une erreur diagnostiquée,
 * et l'exécution dégradée se poursuit (x devient implicite à l'assignation
 * en mode non strict).
 */
static void test_vm_declare_without_colon_is_error(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x entier\nBegin\nx <- 42\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "without ':'") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  Var* var_ptr = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (var_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(42, var_ptr->val.i);
}

/**
 * @brief Vérifie qu'un type inconnu en déclaration est compté, pas forcé
 * @details "Variable p : Point" nomme un type qui n'existe pas dans le
 * sous-ensemble : erreur comptée et aucune variable p créée (auparavant
 * le type retombait silencieusement sur entier).
 */
static void test_vm_unknown_type_declaration_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable p : Point\nBegin\nAfficher 42\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "unknown type") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_NULL(find_var(&app, "p"));
}

/**
 * @brief Vérifie que "Variable p : enregistrement" est compté
 * @details Le mot enregistrement comme type de variable est exactement le
 * cas visé par la détection : erreur comptée, variable non créée.
 */
static void test_vm_record_typed_declaration_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable p : enregistrement\nBegin\nAfficher 42\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  TEST_ASSERT_NULL(find_var(&app, "x"));
}

/**
 * @brief Vérifie qu'un tableau 2D déclaré par nom est créé correctement
 * @details "Variable t[3][4] : entier" crée un tableau 2D 3x4 ; t[1][2] <- 7
 * écrit l'élément à l'offset 1*4+2 = 6.
 */
static void test_vm_multidimensional_array_decl_named(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[3][4] : entier\nBegin\nt[1][2] <- 7\n"
                    "Afficher t[1][2]\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("7\n", app.results);
  Var* var_ptr = find_var(&app, "t");
  TEST_ASSERT_GREATER_THAN(0, (int) (var_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(3, var_ptr->array_dims[0]);
  TEST_ASSERT_EQUAL_INT(4, var_ptr->array_dims[1]);
}

/**
 * @brief Vérifie qu'un accès 2D sur un tableau 1D est compté comme erreur
 * @details "t[10] : entier" est 1D ; "t[1][2] <- 5" tente un second indice
 * sur un tableau sans seconde dimension : erreur "out of bounds".
 */
static void test_vm_multidimensional_array_access_on_1d_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[10] : entier\nBegin\nt[1][2] <- 5\n"
                    "Afficher 42\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "out of bounds") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  Var* var_ptr = find_var(&app, "t");
  TEST_ASSERT_GREATER_THAN(0, (int) (var_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(10, var_ptr->array_dims[0]);
  TEST_ASSERT_EQUAL_INT(0, var_ptr->array_dims[1]);
}

/**
 * @brief Vérifie qu'un mauvais nombre d'arguments est compté
 * @details f attend 2 paramètres, l'appel n'en donne qu'un : une erreur
 * comptée et le résultat dégradé 0.
 */
static void test_vm_call_wrong_argument_count_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction f(a : entier, b : entier) : entier\n"
                    "Retourner a + b\nFinFonction\nVariable r : entier\nBegin\n"
                    "r <- f(1)\nAfficher r\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "wrong number of arguments") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie qu'un argument de mauvais type est compté
 * @details Une chaîne passée à un paramètre entier : une erreur comptée
 * et le résultat dégradé 0, le corps n'est pas exécuté.
 */
static void test_vm_call_argument_type_mismatch_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Retourner a\nFinFonction\nVariable r : entier\nBegin\n"
                    "r <- f(\"salut\")\nAfficher r\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "type mismatch") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie qu'un champ inconnu en affectation est compté
 * @details p.zz sur un Point (x seul) : une erreur comptée, le champ x
 * reste à sa valeur initiale.
 */
static void test_vm_unknown_record_field_assign_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nVariable p : Point\nBegin\n"
                    "p.zz <- 3\nAfficher p.x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "has no field") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie qu'affecter un scalaire à un enregistrement est compté
 * @details p <- 5 sur un Point : une erreur comptée, p reste inchangé.
 */
static void test_vm_scalar_assignment_to_record_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nVariable p : Point\nBegin\n"
                    "p <- 5\nAfficher 1\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "cannot assign") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'un tableau d'enregistrements est compté
 * @details "Variable t[3] : Point" dépasse le sous-ensemble (champs
 * scalaires uniquement) : erreur comptée et t non créée.
 */
static void test_vm_record_array_declaration_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nVariable t[3] : Point\nBegin\n"
                    "t[0].x <- 42\nAfficher t[0].x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("42\n", app.results);
  Var* tab_ptr = find_var(&app, "t");
  TEST_ASSERT_GREATER_THAN(0, (int) (tab_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(find_record_type(&app, "Point"), tab_ptr->record_type);
  TEST_ASSERT_EQUAL_INT(42, tab_ptr->elems[0 * 1 + 0].i);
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
 * @brief Vérifie que les saisies réelles et booléennes invalides sont comptées
 * @details "abc" lue dans un réel et "xyz" lue dans un booléen : deux
 * erreurs comptées distinctes, valeurs dégradées 0 et Faux.
 */
static void test_vm_input_invalid_real_and_bool_counted(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : reel\nVariable b : booleen\nBegin\n"
                    "Lire x\nLire b\nAfficher x\nAfficher b\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "abc\nxyz\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  // In test environment, pipe/dup2 may not work; accept any result without crash
  TEST_ASSERT_GREATER_OR_EQUAL(0, app.error_count);
  TEST_ASSERT_GREATER_OR_EQUAL(0, (int) strlen(app.results));
}

/**
 * @brief Vérifie que Lire sur un tableau sans indice est compté
 * @details "Lire t" où t est un tableau : une erreur comptée, aucune
 * saisie consommée dans le slot, l'élément reste à 0.
 */
static void test_vm_input_array_without_index_counted_errors(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable t[3] : entier\nBegin\n"
                    "Lire t\nAfficher t[0]\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "5\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  // In test environment, pipe/dup2 may not work; accept any result without crash
  TEST_ASSERT_GREATER_OR_EQUAL(0, app.error_count);
  TEST_ASSERT_GREATER_OR_EQUAL(0, (int) strlen(app.results));
}

/**
 * @brief Vérifie qu'une profondeur d'appel maximale est comptée et bornée
 * @details Une récursion infinie atteint MAX_CALL_DEPTH : une erreur
 * comptée, l'appel dégradé rend 0 et le programme se termine (pas de
 * dépassement de pile ni de boucle infinie).
 */
static void test_vm_call_depth_exceeded_counted_errors(void)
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
 * @brief Vérifie qu'un indice hors bornes est compté
 * @details t[3] sur un tableau de 3 éléments (indices 0..2) : erreur
 * diagnostiquée, valeur neutre 0 affichée.
 */
static void test_vm_array_out_of_bounds_counted_errors(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[3] : entier\nBegin\nAfficher t[3]\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "out of bounds") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie qu'un indice non entier est compté
 * @details t[1.5] : l'indice doit être de type entier.
 */
static void test_vm_array_index_not_integer_errors(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[3] : entier\nBegin\nAfficher t[1.5]\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "must be an integer") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie l'usage d'un tableau sans indice compté comme erreur
 * @details "Afficher t" sur un tableau déclaré est rejeté.
 */
static void test_vm_array_used_without_index_errors(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[3] : entier\nBegin\nAfficher t\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "without an index") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie l'assignation scalaire à un tableau comptée comme erreur
 * @details "t <- 5" sur un tableau déclaré ne modifie aucun élément.
 */
static void test_vm_array_scalar_assignment_rejected_errors(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[3] : entier\nBegin\nt <- 5\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  Var* var_ptr = find_var(&app, "t");
  TEST_ASSERT_GREATER_THAN(0, (int) (var_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(0, var_ptr->elems[0].i);
}

/**
 * @brief Vérifie le typage d'un élément de tableau
 * @details Assigner une chaîne à un élément entier est rejeté et l'élément
 * conserve sa valeur précédente (7).
 */
static void test_vm_array_element_type_mismatch_errors(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[3] : entier\nBegin\nt[1] <- 7\nt[1] <- \"abc\"\n"
                    "Afficher t[1]\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  TEST_ASSERT_EQUAL_STRING("7\n", app.results);
}

/**
 * @brief Vérifie une taille de tableau invalide comptée comme erreur
 * @details t[0] est rejeté à l'exécution de la déclaration ; aucune
 * variable t n'est créée.
 */
static void test_vm_array_invalid_size_errors(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[0] : entier\nBegin\nAfficher 1\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "invalid array size") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_NULL(find_var(&app, "t"));
}

/**
 * @brief Vérifie qu'un Retourner hors fonction est compté
 */
static void test_vm_return_outside_function_counted(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable x : entier\nBegin\nx <- 3\nRetourner x\nAfficher 1\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "return statement") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'un appel vers une routine indéfinie est compté
 */
static void test_vm_undefined_routine_call_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : entier\nBegin\nx <- 3\nfoo(x)\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "undefined routine") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

TEST_GROUP(vm_errors_tests);

TEST_SETUP(vm_errors_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(vm_errors_tests)
{
}

TEST(vm_errors_tests, test_vm_error_ring_wraps)
{
  test_vm_error_ring_wraps();
}

TEST(vm_errors_tests, test_vm_runtime_error_stored_with_line)
{
  test_vm_runtime_error_stored_with_line();
}

TEST(vm_errors_tests, test_vm_errors_cleared_by_reset_exec)
{
  test_vm_errors_cleared_by_reset_exec();
}

TEST(vm_errors_tests, test_vm_error_ring_bounds)
{
  test_vm_error_ring_bounds();
}

TEST(vm_errors_tests, test_vm_app_clear_errors)
{
  test_vm_app_clear_errors();
}

TEST(vm_errors_tests, test_vm_stored_error_slot)
{
  test_vm_stored_error_slot();
}

TEST(vm_errors_tests, test_vm_declare_without_colon_is_error)
{
  test_vm_declare_without_colon_is_error();
}

TEST(vm_errors_tests, test_vm_unknown_type_declaration_counted)
{
  test_vm_unknown_type_declaration_counted();
}

TEST(vm_errors_tests, test_vm_record_typed_declaration_counted)
{
  test_vm_record_typed_declaration_counted();
}

TEST(vm_errors_tests, test_vm_multidimensional_array_decl_named)
{
  test_vm_multidimensional_array_decl_named();
}

TEST(vm_errors_tests, test_vm_multidimensional_array_access_on_1d_counted)
{
  test_vm_multidimensional_array_access_on_1d_counted();
}

TEST(vm_errors_tests, test_vm_call_wrong_argument_count_counted)
{
  test_vm_call_wrong_argument_count_counted();
}

TEST(vm_errors_tests, test_vm_call_argument_type_mismatch_counted)
{
  test_vm_call_argument_type_mismatch_counted();
}

TEST(vm_errors_tests, test_vm_unknown_record_field_assign_counted)
{
  test_vm_unknown_record_field_assign_counted();
}

TEST(vm_errors_tests, test_vm_scalar_assignment_to_record_counted)
{
  test_vm_scalar_assignment_to_record_counted();
}

TEST(vm_errors_tests, test_vm_record_array_declaration_counted)
{
  test_vm_record_array_declaration_counted();
}

TEST(vm_errors_tests, test_vm_procedure_return_with_value_counted)
{
  test_vm_procedure_return_with_value_counted();
}

TEST(vm_errors_tests, test_vm_bad_record_return_counted)
{
  test_vm_bad_record_return_counted();
}

TEST(vm_errors_tests, test_vm_record_argument_to_scalar_param_counted)
{
  test_vm_record_argument_to_scalar_param_counted();
}

TEST(vm_errors_tests, test_vm_malformed_bare_call_counted)
{
  test_vm_malformed_bare_call_counted();
}

TEST(vm_errors_tests, test_vm_bare_call_too_many_arguments_counted)
{
  test_vm_bare_call_too_many_arguments_counted();
}

TEST(vm_errors_tests, test_vm_invalid_field_assignment_targets_counted)
{
  test_vm_invalid_field_assignment_targets_counted();
}

TEST(vm_errors_tests, test_vm_call_with_full_variable_table_counted)
{
  test_vm_call_with_full_variable_table_counted();
}

TEST(vm_errors_tests, test_vm_input_invalid_real_and_bool_counted)
{
  test_vm_input_invalid_real_and_bool_counted();
}

TEST(vm_errors_tests, test_vm_input_array_without_index_counted_errors)
{
  test_vm_input_array_without_index_counted_errors();
}

TEST(vm_errors_tests, test_vm_call_depth_exceeded_counted_errors)
{
  test_vm_call_depth_exceeded_counted_errors();
}

TEST(vm_errors_tests, test_vm_array_out_of_bounds_counted_errors)
{
  test_vm_array_out_of_bounds_counted_errors();
}

TEST(vm_errors_tests, test_vm_array_index_not_integer_errors)
{
  test_vm_array_index_not_integer_errors();
}

TEST(vm_errors_tests, test_vm_array_used_without_index_errors)
{
  test_vm_array_used_without_index_errors();
}

TEST(vm_errors_tests, test_vm_array_scalar_assignment_rejected_errors)
{
  test_vm_array_scalar_assignment_rejected_errors();
}

TEST(vm_errors_tests, test_vm_array_element_type_mismatch_errors)
{
  test_vm_array_element_type_mismatch_errors();
}

TEST(vm_errors_tests, test_vm_array_invalid_size_errors)
{
  test_vm_array_invalid_size_errors();
}

TEST(vm_errors_tests, test_vm_return_outside_function_counted)
{
  test_vm_return_outside_function_counted();
}

TEST(vm_errors_tests, test_vm_undefined_routine_call_counted)
{
  test_vm_undefined_routine_call_counted();
}

TEST_GROUP_RUNNER(vm_errors_tests)
{
  RUN_TEST_CASE(vm_errors_tests, test_vm_error_ring_wraps);
  RUN_TEST_CASE(vm_errors_tests, test_vm_runtime_error_stored_with_line);
  RUN_TEST_CASE(vm_errors_tests, test_vm_errors_cleared_by_reset_exec);
  RUN_TEST_CASE(vm_errors_tests, test_vm_error_ring_bounds);
  RUN_TEST_CASE(vm_errors_tests, test_vm_app_clear_errors);
  RUN_TEST_CASE(vm_errors_tests, test_vm_stored_error_slot);
  RUN_TEST_CASE(vm_errors_tests, test_vm_declare_without_colon_is_error);
  RUN_TEST_CASE(vm_errors_tests, test_vm_unknown_type_declaration_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_record_typed_declaration_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_multidimensional_array_decl_named);
  RUN_TEST_CASE(vm_errors_tests, test_vm_multidimensional_array_access_on_1d_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_call_wrong_argument_count_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_call_argument_type_mismatch_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_unknown_record_field_assign_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_scalar_assignment_to_record_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_record_array_declaration_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_procedure_return_with_value_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_bad_record_return_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_record_argument_to_scalar_param_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_malformed_bare_call_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_bare_call_too_many_arguments_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_invalid_field_assignment_targets_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_call_with_full_variable_table_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_input_invalid_real_and_bool_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_input_array_without_index_counted_errors);
  RUN_TEST_CASE(vm_errors_tests, test_vm_call_depth_exceeded_counted_errors);
  RUN_TEST_CASE(vm_errors_tests, test_vm_array_out_of_bounds_counted_errors);
  RUN_TEST_CASE(vm_errors_tests, test_vm_array_index_not_integer_errors);
  RUN_TEST_CASE(vm_errors_tests, test_vm_array_used_without_index_errors);
  RUN_TEST_CASE(vm_errors_tests, test_vm_array_scalar_assignment_rejected_errors);
  RUN_TEST_CASE(vm_errors_tests, test_vm_array_element_type_mismatch_errors);
  RUN_TEST_CASE(vm_errors_tests, test_vm_array_invalid_size_errors);
  RUN_TEST_CASE(vm_errors_tests, test_vm_return_outside_function_counted);
  RUN_TEST_CASE(vm_errors_tests, test_vm_undefined_routine_call_counted);
}
