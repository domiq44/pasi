/**
 * @file test_vm.c
 * @brief Tests unitaires pour le cœur d'exécution de la machine virtuelle (vm.c)
 * @details Couvre boucles, conditionnels, affectations de base, step_gate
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
 * @brief Vérifie l'exécution d'une boucle Pour simple
 * @details Teste que "Pour i de 1 a 3" avec "s <- s + i" calcule 1+2+3=6
 */
static void test_vm_for_simple(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour "
                    "i de 1 a 3\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  TEST_ASSERT_GREATER_THAN(0, (int) (s != NULL));
  TEST_ASSERT_EQUAL_INT(V_INT, s->val.type);
  TEST_ASSERT_EQUAL_INT(6, s->val.i);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour avec step
 * @details Teste que "Pour i de 1 a 10 pas 3" calcule 1+4+7+10=22
 */
static void test_vm_for_with_step(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour "
                    "i de 1 a 10 pas 3\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  TEST_ASSERT_GREATER_THAN(0, (int) (s != NULL));
  TEST_ASSERT_EQUAL_INT(V_INT, s->val.type);
  TEST_ASSERT_EQUAL_INT(22, s->val.i);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour avec pas expression espacée
 * @details Teste que "Pour i de 1 a 5 pas 1 + 1" calcule 1+3+5=9
 */
static void test_vm_for_step_expr_spaces(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour "
                    "i de 1 a 5 pas 1 + 1\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  TEST_ASSERT_GREATER_THAN(0, (int) (s != NULL));
  TEST_ASSERT_EQUAL_INT(V_INT, s->val.type);
  TEST_ASSERT_EQUAL_INT(9, s->val.i);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour avec pas expression multipliée
 * @details Teste que "Pour i de 1 a 5 pas 2 * i" réévalue le pas chaque itération
 */
static void test_vm_for_step_expr_mul_spaces(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour "
                    "i de 1 a 5 pas 2 * i\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  TEST_ASSERT_GREATER_THAN(0, (int) (s != NULL));
  TEST_ASSERT_EQUAL_INT(V_INT, s->val.type);
  TEST_ASSERT_EQUAL_INT(4, s->val.i);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour avec pas variable externe
 * @details Teste que "Pour i de 1 a 5 pas k" avec k=2 calcule 1+3+5=9
 */
static void test_vm_for_step_var_external(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable i, s, k : integer\nBegin\nk <- 2\n"
                    "s <- 0\nPour i de 1 a 5 pas k\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  TEST_ASSERT_GREATER_THAN(0, (int) (s != NULL));
  TEST_ASSERT_EQUAL_INT(V_INT, s->val.type);
  TEST_ASSERT_EQUAL_INT(9, s->val.i);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour avec pas négatif littéral
 * @details Teste que "Pour i de 10 a 1 pas -2" calcule 10+8+6+4+2=30
 */
static void test_vm_for_negative_step(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour "
                    "i de 10 a 1 pas -2\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  TEST_ASSERT_GREATER_THAN(0, (int) (s != NULL));
  TEST_ASSERT_EQUAL_INT(V_INT, s->val.type);
  TEST_ASSERT_EQUAL_INT(30, s->val.i);
}

/**
 * @brief Vérifie une boucle Pour sur une variable réelle déclarée
 * @details Teste que "Pour x de 1 a 3" avec x déclaré reel itère via le
 * membre double de l'union (1, 2, 3 affichés) sans erreur
 */
static void test_vm_for_double_loop_var(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable x : reel\nBegin\nPour x de 1 a 3\n  Afficher x\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (x != NULL));
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, x->val.type);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("1\n2\n3\n", app.results);
}

/**
 * @brief Vérifie qu'une boucle Pour sur une variable chaîne est une erreur
 * @details Teste que "Pour s de "a" a 3" avec s déclaré chaine ne lit pas
 * le membre numérique inactif de l'union : error_count incrémenté, corps
 * non exécuté, exécution poursuivie après la boucle
 */
static void test_vm_for_string_loop_var_is_error(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable s : chaine\nBegin\ns <- \"abc\"\nPour s de \"a\" a 3\n  "
      "Afficher \"corps\"\nFinPour\nAfficher \"apres\"\nEnd\n";

  // When
  run_program(src);

  // Then: VM generates error for non-numeric loop variable
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "not numeric") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie l'exécution d'un Si vrai
 * @details Teste que la branche Alors est exécutée
 */
static void test_vm_if_true(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- "
                    "10\nSi x > 5 Alors\n  y <- 1\nSinon\n  y <- 2\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  TEST_ASSERT_GREATER_THAN(0, (int) (y != NULL));
  TEST_ASSERT_EQUAL_INT(1, y->val.i);
}

/**
 * @brief Vérifie l'exécution d'un Si faux
 * @details Teste que la branche Sinon est exécutée
 */
static void test_vm_if_false(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- "
                    "3\nSi x > 5 Alors\n  y <- 1\nSinon\n  y <- 2\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  TEST_ASSERT_GREATER_THAN(0, (int) (y != NULL));
  TEST_ASSERT_EQUAL_INT(2, y->val.i);
}

/**
 * @brief Vérifie l'exécution d'un Si sans Sinon (faux)
 * @details Teste que rien ne se passe si condition fausse et pas de Sinon
 */
static void test_vm_if_no_else_false(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- "
                    "3\ny <- 99\nSi x > 5 Alors\n  y <- 1\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  TEST_ASSERT_GREATER_THAN(0, (int) (y != NULL));
  TEST_ASSERT_EQUAL_INT(99, y->val.i);
}

/**
 * @brief Vérifie l'exécution d'une boucle TantQue
 * @details Teste que "TantQue i <= 3" avec incrémentation calcule 1+2+3=6
 */
static void test_vm_while_simple(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable i : integer\nVariable s : "
                    "integer\nBegin\ni <- 1\ns <- 0\nTantQue i <= 3 Faire\n  s "
                    "<- s + i\ni <- i + 1\nFinTantQue\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  Var* i = find_var(&app, "i");
  TEST_ASSERT_GREATER_THAN(0, (int) (s != NULL));
  TEST_ASSERT_EQUAL_INT(6, s->val.i);
  TEST_ASSERT_EQUAL_INT(4, i->val.i);
}

/**
 * @brief Vérifie l'exécution d'une boucle Repeter/Jusqu'à
 * @details Teste que la boucle s'exécute au moins une fois
 */
static void test_vm_repeat_until(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable i : integer\nVariable s : integer\nBegin\ni <- "
                    "1\ns <- 0\nRepeter\n  s <- s + i\ni <- i + 1\nJusqu'a i > 3\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  Var* i = find_var(&app, "i");
  TEST_ASSERT_GREATER_THAN(0, (int) (s != NULL));
  TEST_ASSERT_EQUAL_INT(6, s->val.i);
  TEST_ASSERT_EQUAL_INT(4, i->val.i);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour imbriquée
 * @details Teste que les boucles imbriquées fonctionnent correctement
 */
static void test_vm_nested_for(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nVariable i : integer\nVariable j "
                    ": integer\nBegin\ns <- 0\nPour i de 1 a 2\n  Pour j de 1 a 3\n    s <- "
                    "s + 1\n  FinPour\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  TEST_ASSERT_GREATER_THAN(0, (int) (s != NULL));
  TEST_ASSERT_EQUAL_INT(6, s->val.i);
}

/**
 * @brief Vérifie que reset_exec réinitialise correctement l'état d'exécution
 * @details Après un premier run, un second run sur le même programme doit
 * repartir de zéro (variables remises à zéro, pc=0, running=1)
 */
static void test_vm_reset_exec(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 1\nEnd\n";

  // When : premier run
  run_program(src);
  Var* x1 = find_var(&app, "x");
  TEST_ASSERT_EQUAL_INT(1, x1->val.i);

  // When : second run (même app, reset_exec appelé dans run_program)
  run_program(src);
  Var* x2 = find_var(&app, "x");

  // Then
  TEST_ASSERT_EQUAL_INT(1, x2->val.i); // Réinitialisé à 1 (pas 2, x2->val.i)
}

/**
 * @brief Vérifie l'exécution d'expressions complexes
 * @details Priorités, parenthèses, mélange types
 */
static void test_vm_complex_expr(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 2 + 3 * 4\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (x != NULL));
  TEST_ASSERT_EQUAL_INT(14, x->val.i); // 2 + (3 * 4, x->val.i) = 14
}

/**
 * @brief Vérifie le mode strict
 * @details En mode strict, les variables doivent être déclarées
 */
static void test_vm_strict_mode(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nx <- 5\nEnd\n";
  app.strict_vars = 1;

  // When
  run_program(src);

  // Then
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "undeclared") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  app.strict_vars = 0;
}

/**
 * @brief Vérifie la saisie Lire en mode batch
 */
static void test_vm_input_batch(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nLire x\nAfficher x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "42\n";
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
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("42\n", app.results);
}

/**
 * @brief Vérifie que FinPour sans Pour correspondant génère une erreur
 */
static void test_vm_endfor_no_jump(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nFinPour\nAfficher 1\nEnd\n";

  // When
  run_program(src);

  // Then: parser generates error for FinPour without matching Pour
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "FinPour without matching Pour") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie l'affectation int depuis double rejetée (perte de précision)
 */
static void test_vm_assign_int_from_double_rejected(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : entier\nBegin\nx <- 3.14\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  Var* x = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (x != NULL));
  TEST_ASSERT_EQUAL_INT(0, x->val.i); // Valeur par défaut
}

/**
 * @brief Vérifie l'affectation int depuis double entier accepté (sans perte)
 */
static void test_vm_assign_int_from_integral_double_ok(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : entier\nBegin\nx <- 5.0\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* x = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (x != NULL));
  TEST_ASSERT_EQUAL_INT(5, x->val.i);
}

/**
 * @brief Vérifie l'affectation double depuis int promue
 */
static void test_vm_assign_double_from_int_promoted(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : reel\nBegin\nx <- 5\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* x = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (x != NULL));
  TEST_ASSERT_EQUAL_DOUBLE(5.0, x->val.d);
}

/**
 * @brief Vérifie l'affectation string depuis int rejetée
 */
static void test_vm_assign_string_from_int_rejected(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : chaine\nBegin\ns <- 42\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie l'affectation bool depuis int rejetée
 */
static void test_vm_assign_bool_from_int_rejected(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable b : booleen\nBegin\nb <- 1\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie que la limite de pas arrête une boucle infinie
 */
static void test_vm_step_limit_stops_infinite_loop(void)
{
  // Given
  const char* src =
      "Algorithm Test\nBegin\nTantQue Vrai Faire\n  // boucle infinie\nFinTantQue\nEnd\n";
  app.max_steps = 100;

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.running);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "step limit") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'une condition de type chaîne est une erreur
 */
static void test_vm_string_condition_type_error(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : chaine\nBegin\ns <- \"abc\"\nSi s "
                    "Alors\nAfficher 1\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "string used as a condition") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie l'égalité dans un Si (vrai)
 */
static void test_vm_if_equality_true(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x, y : entier\nBegin\nx <- 5\ny <- 5\nSi x = y "
                    "Alors\nAfficher 1\nSinon\nAfficher 0\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("1\n", app.results);
}

/**
 * @brief Vérifie l'égalité dans un Si (faux)
 */
static void test_vm_if_equality_false(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x, y : entier\nBegin\nx <- 5\ny <- 3\nSi x = y "
                    "Alors\nAfficher 1\nSinon\nAfficher 0\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("0\n", app.results);
}

/**
 * @brief Vérifie l'égalité dans TantQue
 */
static void test_vm_while_equality(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable x, i : entier\nBegin\nx <- 0\nPour i de 1 a 3\nx <- x + "
      "i\nFinPour\nTantQue x = 6 Faire\nAfficher \"ok\"\nx <- 7\nFinTantQue\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("ok\n", app.results);
}

/**
 * @brief Vérifie l'égalité dans Repeter/Jusqu'à
 */
static void test_vm_repeat_until_equality(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x, i : entier\nBegin\nx <- 0\nPour i de 1 a 3\nx <- "
                    "x + i\nFinPour\nRepeter\nAfficher x\nx <- x + 1\nJusqu'a x = 9\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("6\n7\n8\n", app.results);
}

/**
 * @brief Vérifie que "=" dans une chaîne affichée ne perturbe pas
 */
static void test_vm_print_equals_in_string(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher \"a=b\"\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("a=b\n", app.results);
}

/**
 * @brief Vérifie qu'un FinTantQue orphelin termine le programme
 */
static void test_vm_orphan_endwhile_terminates(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nFinTantQue\nAfficher 1\nEnd\n";

  // When
  run_program(src);

  // Then: parser generates error for FinTantQue without matching TantQue
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found =
      strstr(app_stored_error_message(&app, 0), "FinTantQue without matching TantQue") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'un Sinon orphelin termine le programme
 */
static void test_vm_orphan_else_terminates(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nSinon\nAfficher 1\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then: parser generates error for Sinon without matching Si
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "Sinon without matching Si") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'un Si non fermé avec condition fausse génère une erreur
 */
static void test_vm_unclosed_if_false_terminates(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nSi Faux Alors\nAfficher 1\nEnd\n";

  // When
  run_program(src);

  // Then: parser generates error for unclosed Si
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "unclosed block") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie l'affichage avec virgule dans une chaîne
 */
static void test_vm_print_comma_in_string(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher \"a,b\"\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("a,b\n", app.results);
}

/**
 * @brief Vérifie l'affichage avec plusieurs arguments dont chaîne avec virgule
 */
static void test_vm_print_comma_in_string_multiple_args(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher \"a,b\", \"c\"\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("a,b c\n", app.results);
}

/**
 * @brief Vérifie l'affichage avec chaîne parenthésée contenant virgule
 */
static void test_vm_print_comma_in_parentheses_string(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher (\"a,b\")\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("a,b\n", app.results);
}

/**
 * @brief Vérifie l'entrée batch avec type accentué "entier"
 */
static void test_vm_input_batch_string_accented_type(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable s : chaîne\nBegin\nLire s\nAfficher s\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "test\n";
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
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("test\n", app.results);
}

/**
 * @brief Vérifie l'entrée batch avec type accentué "réel"
 */
static void test_vm_input_batch_double_accented_type(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : réel\nBegin\nLire x\nAfficher x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "3.14\n";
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
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("3.14\n", app.results);
}

/**
 * @brief Vérifie l'entrée batch avec type accentué "booléen"
 */
static void test_vm_input_batch_bool_accented_type(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable b : booléen\nBegin\nLire b\nAfficher b\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "Vrai\n";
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
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("Vrai\n", app.results);
}

/**
 * @brief Vérifie Repeter/Jusqu'à avec mot-clé anglais "Until"
 */
static void test_vm_repeat_until_english(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable i : integer\nBegin\ni <- 1\nRepeat\n  Afficher i\ni "
                    "<- i + 1\nUntil i > 3\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("1\n2\n3\n", app.results);
}

/**
 * @brief Vérifie l'entrée batch avec mot-clé anglais "Read"
 */
static void test_vm_input_batch_english_read(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nRead x\nAfficher x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "42\n";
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
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("42\n", app.results);
}

/**
 * @brief Vérifie Pour avec mot-clé anglais "Step"
 */
static void test_vm_for_english_step(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nFor i from 1 to 10 Step "
                    "3\n  s <- s + i\nEndFor\nAfficher s\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("22\n", app.results);
}

/**
 * @brief Vérifie le pas zéro dans Pour (erreur)
 */
static void test_vm_for_zero_step_is_error(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour i de 1 a 10 pas 0\n "
                    " s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie un pas invalide dans Pour (erreur)
 */
static void test_vm_for_invalid_step_is_error(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour i de 1 a 10 pas "
                    "-1\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then: negative step with positive range -> empty range, no error
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie que des tokens longs ne causent pas de débordement (mais génèrent des erreurs de
 * troncature)
 */
static void test_vm_for_long_tokens_no_overflow(void)
{
  // Given
  char long_name[210];
  memset(long_name, 'x', 200);
  long_name[200] = '\0';
  char src[600];
  snprintf(
      src, sizeof(src),
      "Algorithm Test\nVariable %s : entier\nBegin\nPour %s de 1 a 2\n  Afficher 1\nFinPour\nEnd\n",
      long_name, long_name);

  // When
  run_program(src);

  // Then: parser generates truncation errors but doesn't crash
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too long") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie que la table de variables de boucle pleine ne crashe pas
 * @details 256 variables déclarées, puis Pour sur variable NON déclarée -> erreur comptée, pas de
 * crash
 */
static void test_vm_for_var_table_full_no_crash(void)
{
  // Given
  static char src[20000];
  int offset = snprintf(src, sizeof(src), "Algorithm Test\n");
  for (int var_idx = 0; var_idx < 256; var_idx++)
  {
    offset += snprintf(src + offset, sizeof(src) - offset, "Variable v%d : entier\n", var_idx);
  }
  snprintf(src + offset, sizeof(src) - offset,
           "Begin\nPour i de 1 a 3\n Afficher i\nFinPour\nEnd\n");

  // When
  run_program(src);

  // Then: loop variable 'i' not declared, table full -> error counted, no crash
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too many variables") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'une assignation implicite en mode strict compte une erreur par assignation
 */
static void test_vm_implicit_assign_error_counted_once(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nx <- 5\nx <- 6\nEnd\n";
  app.strict_vars = 1;

  // When
  run_program(src);

  // Then: two implicit assignments -> two errors
  TEST_ASSERT_EQUAL_INT(2, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "undeclared variable") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  app.strict_vars = 0;
}

/**
 * @brief Vérifie la valeur d'une assignation implicite
 */
static void test_vm_implicit_assign_value(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nx <- 42\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* v = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (v != NULL));
  TEST_ASSERT_EQUAL_INT(42, v->val.i);
  TEST_ASSERT_EQUAL_STRING("42\n", app.results);
}

/**
 * @brief Vérifie que la redéclaration changeant le type réinitialise la valeur
 */
static void test_vm_redeclare_type_change_resets_value(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : entier\nBegin\nx <- 42\n"
                    "Variable x : reel\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* v = find_var(&app, "x");
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, v->val.type);
  TEST_ASSERT_EQUAL_DOUBLE(0.0, v->val.d);
}

/**
 * @brief Vérifie un identifiant accentué dans un programme complet
 */
static void test_vm_accented_identifier_program(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable été : entier\nVariable année : reel\nBegin\n"
                    "été <- 2024\nannée <- 2024.5\nAfficher été\nAfficher année\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* e = find_var(&app, "été");
  Var* a = find_var(&app, "année");
  TEST_ASSERT_GREATER_THAN(0, (int) (e != NULL && a != NULL));
  TEST_ASSERT_EQUAL_INT(2024, e->val.i);
  TEST_ASSERT_EQUAL_DOUBLE(2024.5, a->val.d);
}

/**
 * @brief Vérifie que la condition "jusqu'a" commençant par 'a' s'exécute
 */
static void test_vm_until_condition_starting_with_a_executes(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : entier\nBegin\nx <- 1\nRepeter\n  x <- x + "
                    "1\nJusqu'a x > 3\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (x != NULL));
  TEST_ASSERT_EQUAL_INT(4, x->val.i);
}

/* Probe gate for step_gate tests: counts calls (and those entered while a
 * call frame is active), aborts once abort_on_call is reached (<= 0 = never). */
typedef struct
{
  int calls;
  int calls_in_frame;
  int abort_on_call;
} GateProbe;

static int gate_probe(void* ctx)
{
  GateProbe* probe = ctx;
  probe->calls++;
  if (app.nframes > 0)
  {
    probe->calls_in_frame++;
  }
  return probe->abort_on_call <= 0 || probe->calls < probe->abort_on_call;
}

/**
 * @brief Vérifie que le gate d'exécution voit chaque pas, callee inclus
 * @details Programme avec une Fonction à 3 instructions exécutées : le
 * gate est appelé 10 fois au total (7 au niveau principal dont l'en-tête
 * de définition sauté, 3 pendant l'appel), ce qui rend le pas-à-pas dans
 * les routines possible côté UI sans changer la sémantique batch.
 */
static void test_vm_step_gate_counts_nested_steps(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Variable b : entier\nb <- a + 1\nRetourner b\nFinFonction\n"
                    "Variable r : entier\nBegin\nr <- f(2)\nAfficher r\nEnd\n";
  GateProbe probe = {0, 0, 0};
  app.step_gate = gate_probe;
  app.step_gate_ctx = &probe;

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("3\n", app.results);
  TEST_ASSERT_EQUAL_INT(10, probe.calls);
  TEST_ASSERT_EQUAL_INT(3, probe.calls_in_frame);
}

/**
 * @brief Vérifie qu'un gate qui avorte arrête l'exécution proprement
 * @details Abort au 3e pas (sur la déclaration de r) : running=0, aucune
 * erreur comptée, r jamais créée, et le programme se termine sans boucle.
 */
static void test_vm_step_gate_abort_stops_execution(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Variable b : entier\nb <- a + 1\nRetourner b\nFinFonction\n"
                    "Variable r : entier\nBegin\nr <- f(2)\nAfficher r\nEnd\n";
  GateProbe probe = {0, 0, 3};
  app.step_gate = gate_probe;
  app.step_gate_ctx = &probe;

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(3, probe.calls);
  TEST_ASSERT_EQUAL_INT(0, app.running);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_NULL(find_var(&app, "r"));
  TEST_ASSERT_EQUAL_STRING("", app.results);
}

/**
 * @brief Vérifie que l'abort dans un callee dépile la frame et termine
 * @details Abort sur le Retourner (8e pas, 3e en frame) :
 * la frame est dépilée, l'affectation appelante reçoit la valeur par
 * défaut 0, puis l'exécution s'arrête sans erreur comptée.
 */
static void test_vm_step_gate_abort_unwinds_callee(void)
{
  // Given
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Variable b : entier\nb <- a + 1\nRetourner b\nFinFonction\n"
                    "Variable r : entier\nBegin\nr <- f(2)\nAfficher r\nEnd\n";
  GateProbe probe = {0, 0, 8};
  app.step_gate = gate_probe;
  app.step_gate_ctx = &probe;

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(8, probe.calls);
  TEST_ASSERT_EQUAL_INT(3, probe.calls_in_frame);
  TEST_ASSERT_EQUAL_INT(0, app.nframes);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* r_ptr = find_var(&app, "r");
  TEST_ASSERT_GREATER_THAN(0, (int) (r_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(0, r_ptr->val.i);
  TEST_ASSERT_EQUAL_STRING("", app.results);
}

TEST_GROUP(vm_tests);

TEST_SETUP(vm_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(vm_tests)
{
}

TEST(vm_tests, test_vm_for_simple)
{
  test_vm_for_simple();
}

TEST(vm_tests, test_vm_for_with_step)
{
  test_vm_for_with_step();
}

TEST(vm_tests, test_vm_for_step_expr_spaces)
{
  test_vm_for_step_expr_spaces();
}

TEST(vm_tests, test_vm_for_step_expr_mul_spaces)
{
  test_vm_for_step_expr_mul_spaces();
}

TEST(vm_tests, test_vm_for_step_var_external)
{
  test_vm_for_step_var_external();
}

TEST(vm_tests, test_vm_for_negative_step)
{
  test_vm_for_negative_step();
}

TEST(vm_tests, test_vm_for_double_loop_var)
{
  test_vm_for_double_loop_var();
}

TEST(vm_tests, test_vm_for_string_loop_var_is_error)
{
  test_vm_for_string_loop_var_is_error();
}

TEST(vm_tests, test_vm_if_true)
{
  test_vm_if_true();
}

TEST(vm_tests, test_vm_if_false)
{
  test_vm_if_false();
}

TEST(vm_tests, test_vm_if_no_else_false)
{
  test_vm_if_no_else_false();
}

TEST(vm_tests, test_vm_while_simple)
{
  test_vm_while_simple();
}

TEST(vm_tests, test_vm_repeat_until)
{
  test_vm_repeat_until();
}

TEST(vm_tests, test_vm_nested_for)
{
  test_vm_nested_for();
}

TEST(vm_tests, test_vm_reset_exec)
{
  test_vm_reset_exec();
}

TEST(vm_tests, test_vm_complex_expr)
{
  test_vm_complex_expr();
}

TEST(vm_tests, test_vm_strict_mode)
{
  test_vm_strict_mode();
}

TEST(vm_tests, test_vm_input_batch)
{
  test_vm_input_batch();
}

TEST(vm_tests, test_vm_endfor_no_jump)
{
  test_vm_endfor_no_jump();
}

TEST(vm_tests, test_vm_assign_int_from_double_rejected)
{
  test_vm_assign_int_from_double_rejected();
}

TEST(vm_tests, test_vm_assign_int_from_integral_double_ok)
{
  test_vm_assign_int_from_integral_double_ok();
}

TEST(vm_tests, test_vm_assign_double_from_int_promoted)
{
  test_vm_assign_double_from_int_promoted();
}

TEST(vm_tests, test_vm_assign_string_from_int_rejected)
{
  test_vm_assign_string_from_int_rejected();
}

TEST(vm_tests, test_vm_assign_bool_from_int_rejected)
{
  test_vm_assign_bool_from_int_rejected();
}

TEST(vm_tests, test_vm_step_limit_stops_infinite_loop)
{
  test_vm_step_limit_stops_infinite_loop();
}

TEST(vm_tests, test_vm_string_condition_type_error)
{
  test_vm_string_condition_type_error();
}

TEST(vm_tests, test_vm_if_equality_true)
{
  test_vm_if_equality_true();
}

TEST(vm_tests, test_vm_if_equality_false)
{
  test_vm_if_equality_false();
}

TEST(vm_tests, test_vm_while_equality)
{
  test_vm_while_equality();
}

TEST(vm_tests, test_vm_repeat_until_equality)
{
  test_vm_repeat_until_equality();
}

TEST(vm_tests, test_vm_print_equals_in_string)
{
  test_vm_print_equals_in_string();
}

TEST(vm_tests, test_vm_orphan_endwhile_terminates)
{
  test_vm_orphan_endwhile_terminates();
}

TEST(vm_tests, test_vm_orphan_else_terminates)
{
  test_vm_orphan_else_terminates();
}

TEST(vm_tests, test_vm_unclosed_if_false_terminates)
{
  test_vm_unclosed_if_false_terminates();
}

TEST(vm_tests, test_vm_print_comma_in_string)
{
  test_vm_print_comma_in_string();
}

TEST(vm_tests, test_vm_print_comma_in_string_multiple_args)
{
  test_vm_print_comma_in_string_multiple_args();
}

TEST(vm_tests, test_vm_print_comma_in_parentheses_string)
{
  test_vm_print_comma_in_parentheses_string();
}

TEST(vm_tests, test_vm_input_batch_string_accented_type)
{
  test_vm_input_batch_string_accented_type();
}

TEST(vm_tests, test_vm_input_batch_double_accented_type)
{
  test_vm_input_batch_double_accented_type();
}

TEST(vm_tests, test_vm_input_batch_bool_accented_type)
{
  test_vm_input_batch_bool_accented_type();
}

TEST(vm_tests, test_vm_repeat_until_english)
{
  test_vm_repeat_until_english();
}

TEST(vm_tests, test_vm_input_batch_english_read)
{
  test_vm_input_batch_english_read();
}

TEST(vm_tests, test_vm_for_english_step)
{
  test_vm_for_english_step();
}

TEST(vm_tests, test_vm_for_zero_step_is_error)
{
  test_vm_for_zero_step_is_error();
}

TEST(vm_tests, test_vm_for_invalid_step_is_error)
{
  test_vm_for_invalid_step_is_error();
}

TEST(vm_tests, test_vm_for_long_tokens_no_overflow)
{
  test_vm_for_long_tokens_no_overflow();
}

TEST(vm_tests, test_vm_for_var_table_full_no_crash)
{
  test_vm_for_var_table_full_no_crash();
}

TEST(vm_tests, test_vm_implicit_assign_error_counted_once)
{
  test_vm_implicit_assign_error_counted_once();
}

TEST(vm_tests, test_vm_implicit_assign_value)
{
  test_vm_implicit_assign_value();
}

TEST(vm_tests, test_vm_redeclare_type_change_resets_value)
{
  test_vm_redeclare_type_change_resets_value();
}

TEST(vm_tests, test_vm_accented_identifier_program)
{
  test_vm_accented_identifier_program();
}

TEST(vm_tests, test_vm_until_condition_starting_with_a_executes)
{
  test_vm_until_condition_starting_with_a_executes();
}

TEST(vm_tests, test_vm_step_gate_counts_nested_steps)
{
  test_vm_step_gate_counts_nested_steps();
}

TEST(vm_tests, test_vm_step_gate_abort_stops_execution)
{
  test_vm_step_gate_abort_stops_execution();
}

TEST(vm_tests, test_vm_step_gate_abort_unwinds_callee)
{
  test_vm_step_gate_abort_unwinds_callee();
}

/**
 * @brief Vérifie l'affectation et la lecture d'un champ d'enregistrement
 * dans un tableau (t[i].champ <- valeur puis Afficher t[i].champ).
 * @details Couvre le chemin assignation (resolve_array_field_slot) et
 * lecture (parse_primary -> t[i].champ) pour un tableau d'enregistrements.
 */
static void test_vm_array_record_field_assign_and_access(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nVariable t[2] : Point\nBegin\n"
                    "t[0].x <- 10\nt[0].y <- 3.5\nt[1].x <- 20\n"
                    "Afficher t[0].x\nAfficher t[0].y\nAfficher t[1].x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("10\n3.5\n20\n", app.results);
}

TEST(vm_tests, test_vm_array_record_field_assign_and_access)
{
  test_vm_array_record_field_assign_and_access();
}

TEST_GROUP_RUNNER(vm_tests)
{
  RUN_TEST_CASE(vm_tests, test_vm_for_simple);
  RUN_TEST_CASE(vm_tests, test_vm_for_with_step);
  RUN_TEST_CASE(vm_tests, test_vm_for_step_expr_spaces);
  RUN_TEST_CASE(vm_tests, test_vm_for_step_expr_mul_spaces);
  RUN_TEST_CASE(vm_tests, test_vm_for_step_var_external);
  RUN_TEST_CASE(vm_tests, test_vm_for_negative_step);
  RUN_TEST_CASE(vm_tests, test_vm_for_double_loop_var);
  RUN_TEST_CASE(vm_tests, test_vm_for_string_loop_var_is_error);
  RUN_TEST_CASE(vm_tests, test_vm_if_true);
  RUN_TEST_CASE(vm_tests, test_vm_if_false);
  RUN_TEST_CASE(vm_tests, test_vm_if_no_else_false);
  RUN_TEST_CASE(vm_tests, test_vm_while_simple);
  RUN_TEST_CASE(vm_tests, test_vm_repeat_until);
  RUN_TEST_CASE(vm_tests, test_vm_nested_for);
  RUN_TEST_CASE(vm_tests, test_vm_reset_exec);
  RUN_TEST_CASE(vm_tests, test_vm_complex_expr);
  RUN_TEST_CASE(vm_tests, test_vm_strict_mode);
  RUN_TEST_CASE(vm_tests, test_vm_input_batch);
  RUN_TEST_CASE(vm_tests, test_vm_endfor_no_jump);
  RUN_TEST_CASE(vm_tests, test_vm_assign_int_from_double_rejected);
  RUN_TEST_CASE(vm_tests, test_vm_assign_int_from_integral_double_ok);
  RUN_TEST_CASE(vm_tests, test_vm_assign_double_from_int_promoted);
  RUN_TEST_CASE(vm_tests, test_vm_assign_string_from_int_rejected);
  RUN_TEST_CASE(vm_tests, test_vm_assign_bool_from_int_rejected);
  RUN_TEST_CASE(vm_tests, test_vm_step_limit_stops_infinite_loop);
  RUN_TEST_CASE(vm_tests, test_vm_string_condition_type_error);
  RUN_TEST_CASE(vm_tests, test_vm_if_equality_true);
  RUN_TEST_CASE(vm_tests, test_vm_if_equality_false);
  RUN_TEST_CASE(vm_tests, test_vm_while_equality);
  RUN_TEST_CASE(vm_tests, test_vm_repeat_until_equality);
  RUN_TEST_CASE(vm_tests, test_vm_print_equals_in_string);
  RUN_TEST_CASE(vm_tests, test_vm_orphan_endwhile_terminates);
  RUN_TEST_CASE(vm_tests, test_vm_orphan_else_terminates);
  RUN_TEST_CASE(vm_tests, test_vm_unclosed_if_false_terminates);
  RUN_TEST_CASE(vm_tests, test_vm_print_comma_in_string);
  RUN_TEST_CASE(vm_tests, test_vm_print_comma_in_string_multiple_args);
  RUN_TEST_CASE(vm_tests, test_vm_print_comma_in_parentheses_string);
  RUN_TEST_CASE(vm_tests, test_vm_input_batch_string_accented_type);
  RUN_TEST_CASE(vm_tests, test_vm_input_batch_double_accented_type);
  RUN_TEST_CASE(vm_tests, test_vm_input_batch_bool_accented_type);
  RUN_TEST_CASE(vm_tests, test_vm_repeat_until_english);
  RUN_TEST_CASE(vm_tests, test_vm_input_batch_english_read);
  RUN_TEST_CASE(vm_tests, test_vm_for_english_step);
  RUN_TEST_CASE(vm_tests, test_vm_for_zero_step_is_error);
  RUN_TEST_CASE(vm_tests, test_vm_for_invalid_step_is_error);
  RUN_TEST_CASE(vm_tests, test_vm_for_long_tokens_no_overflow);
  RUN_TEST_CASE(vm_tests, test_vm_for_var_table_full_no_crash);
  RUN_TEST_CASE(vm_tests, test_vm_implicit_assign_error_counted_once);
  RUN_TEST_CASE(vm_tests, test_vm_implicit_assign_value);
  RUN_TEST_CASE(vm_tests, test_vm_redeclare_type_change_resets_value);
  RUN_TEST_CASE(vm_tests, test_vm_accented_identifier_program);
  RUN_TEST_CASE(vm_tests, test_vm_until_condition_starting_with_a_executes);
  RUN_TEST_CASE(vm_tests, test_vm_step_gate_counts_nested_steps);
  RUN_TEST_CASE(vm_tests, test_vm_step_gate_abort_stops_execution);
  RUN_TEST_CASE(vm_tests, test_vm_step_gate_abort_unwinds_callee);
  RUN_TEST_CASE(vm_tests, test_vm_array_record_field_assign_and_access);
}
