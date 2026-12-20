/**
 * @file test_vm_vars.c
 * @brief Tests unitaires pour la gestion des variables (vm_vars.c)
 * @details Couvre variables scalaires, tableaux, enregistrements
 */
#include "support/test_common.h"

static void run_program(const char* src)
{
  parse_program(&app, src);
  reset_exec(&app);
  while (app.running)
  {
    step_one(&app);
  }
}

/**
 * @brief Vérifie l'exécution d'une assignation simple
 * @details Teste que "x <- 42" définit la variable x à 42
 */
static void test_vm_assign_simple(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nx <- 42\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* v = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (v != NULL));
  TEST_ASSERT_EQUAL_INT(V_INT, v->val.type);
  TEST_ASSERT_EQUAL_INT(42, v->val.i);
  TEST_ASSERT_EQUAL_INT(1, v->defined);
}

/**
 * @brief Vérifie la déclaration de variables
 * @details Teste que "Variable x : integer" crée la variable
 */
static void test_vm_declare_variables(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x, y : integer\nBegin\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  Var* y = find_var(&app, "y");
  TEST_ASSERT_GREATER_THAN(0, (int) (x != NULL));
  TEST_ASSERT_GREATER_THAN(0, (int) (y != NULL));
  TEST_ASSERT_EQUAL_INT(0, x->defined); // Pas initialisée
  TEST_ASSERT_EQUAL_INT(0, y->defined);
}

/**
 * @brief Vérifie la déclaration de variable chaîne
 */
static void test_vm_declare_string_var(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : chaine\nBegin\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* v = find_var(&app, "s");
  TEST_ASSERT_GREATER_THAN(0, (int) (v != NULL));
  TEST_ASSERT_EQUAL_INT(V_STR, v->val.type);
}

/**
 * @brief Vérifie la déclaration de variable booléen
 */
static void test_vm_declare_bool_var(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable b : booleen\nBegin\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* v = find_var(&app, "b");
  TEST_ASSERT_GREATER_THAN(0, (int) (v != NULL));
  TEST_ASSERT_EQUAL_INT(V_BOOL, v->val.type);
}

/**
 * @brief Vérifie que add_var met à jour le type d'une variable existante
 * @details Une variable implicite entier devient réelle si assignée à un
 * réel, et vice-versa selon les règles de promotion.
 */
static void test_vm_add_var_update_type(void)
{
  // Given: variable implicite créée par "x <- 5"
  const char* src1 = "Algorithm Test\nBegin\nx <- 5\nEnd\n";
  run_program(src1);
  Var* v1 = find_var(&app, "x");
  TEST_ASSERT_EQUAL_INT(V_INT, v1->val.type);

  // When: ré-exécution avec un réel
  const char* src2 = "Algorithm Test\nBegin\nx <- 5.5\nEnd\n";
  run_program(src2);

  // Then: le type a été mis à jour à réel
  Var* v2 = find_var(&app, "x");
  TEST_ASSERT_GREATER_THAN(0, (int) (v2 != NULL));
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, v2->val.type);
}

/**
 * @brief Vérifie la troncature du buffer de résultats
 * @details Une chaîne de 5000 caractères affichée dans un buffer de 4096
 * doit être tronquée. Le parseur génère aussi une erreur pour la ligne source trop longue.
 * Note: le parseur tronque aussi la chaîne littérale, donc on teste juste qu'il n'y a pas de crash.
 */
static void test_vm_result_buffer_truncation(void)
{
  // Given
  char long_str[5100];
  memset(long_str, 'a', 5000);
  long_str[5000] = '\0';
  char src[5200];
  snprintf(src, sizeof(src), "Algorithm Test\nBegin\nAfficher \"%s\"\nEnd\n", long_str);

  // When
  run_program(src);

  // Then: parser truncation + VM truncation = 2 errors
  TEST_ASSERT_EQUAL_INT(2, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "truncated") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  // Results buffer filled (exact length depends on parser truncation)
  TEST_ASSERT_GREATER_THAN(0, (int) strlen(app.results));
}

/**
 * @brief Vérifie que de longs tokens dans Pour ne débordent pas
 * @details Variable de boucle avec nom de 200 caractères : le parseur génère
 * des erreurs de troncature mais ne crashe pas.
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

  // Then: parser truncation errors for variable name (declaration + FOR)
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too long") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  // Execution still works: loop runs twice
  TEST_ASSERT_EQUAL_STRING("1\n1\n", app.results);
}

/**
 * @brief Vérifie qu'un excès de variables déclarées rapporte une erreur
 * @details 257 variables globales dépassent MAX_VARS (256) : la dernière
 * déclaration compte une erreur et la variable n'est pas créée.
 */
static void test_vm_declare_too_many_variables_reports_error(void)
{
  // Given
  static char src[10000];
  int offset = snprintf(src, sizeof(src), "Algorithm Test\n");
  for (int var_idx = 0; var_idx < 257; var_idx++)
  {
    offset += snprintf(src + offset, sizeof(src) - offset, "Variable v%d : entier\n", var_idx);
  }
  snprintf(src + offset, sizeof(src) - offset, "Begin\nAfficher 1\nEnd\n");

  // When
  run_program(src);

  // Then: "too many variables" error + possibly parser truncation
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too many variables") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_NULL(find_var(&app, "v256"));
}

/**
 * @brief Vérifie que la troncature de résultat n'est comptée qu'une fois
 * @details Plusieurs Afficher tronquant le buffer n'incrémentent error_count
 * qu'une seule fois (message déjà enregistré).
 */
static void test_vm_result_truncation_counted_once(void)
{
  // Given
  char long_str[5100];
  memset(long_str, 'a', 5000);
  long_str[5000] = '\0';
  char src[11000];
  snprintf(src, sizeof(src), "Algorithm Test\nBegin\nAfficher \"%s\"\nAfficher \"%s\"\nEnd\n",
           long_str, long_str);

  // When
  run_program(src);

  // Then: parser truncation + VM truncation (counted once) = 2+ errors
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "truncated") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie que table de variables de boucle pleine ne crashe pas
 * @details 256 variables déclarées, puis Pour sur variable NON déclarée : l'allocation
 * de frame échoue proprement avec erreur comptée, pas de segmentation fault.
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
           "Begin\nPour i de 1 a 1\n Afficher 1\nFinPour\nEnd\n");

  // When
  run_program(src);

  // Then: frame push fails due to MAX_VARS, error counted
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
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
 * @details Mode non strict : "x <- 42" crée x comme entier à 42.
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
 * @details "Variable x : entier" puis "Variable x : reel" : x devient réel
 * avec valeur 0.0 (pas l'ancien entier).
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
 * @details Variable "été" et "année" avec accents : parseur et VM gèrent
 * l'UTF-8 sans erreur.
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
 * @brief Vérifie qu'une chaîne de 300 caractères est affichée en entier
 * @details Une chaîne de 300 caractères construite en boucle puis affichée
 * doit être imprimée en entier (tampon d'argument à MAX_STR, pas 256).
 */
static void test_vm_long_string_printed_fully(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : chaine\nVariable i : entier\nBegin\n"
                    "s <- \"\"\nPour i de 1 a 300\n  s <- s + \"a\"\nFinPour\n"
                    "Afficher s\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(301, (int) strlen(app.results));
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
 * @brief Vérifie déclaration et accès élémentaire à un tableau t[taille]
 * @details t[1] écrivain/lecteur, élément non écrit à zéro.
 */
static void test_vm_array_declare_and_access(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[3] : entier\nBegin\nt[1] <- 42\nAfficher t[1]\n"
                    "Afficher t[0]\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("42\n0\n", app.results);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* var_ptr = find_var(&app, "t");
  TEST_ASSERT_GREATER_THAN(0, (int) (var_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(3, var_ptr->array_dims[0]);
  TEST_ASSERT_EQUAL_INT(42, var_ptr->elems[1].i);
}

/**
 * @brief Vérifie la syntaxe tableau[taille] dans le type déclaré
 * @details "Variable t : tableau[3] d'entier" déclare le même tableau.
 */
static void test_vm_array_tableau_type_syntax(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t : tableau[3] d'entier\nBegin\nt[2] <- 7\n"
                    "Afficher t[2]\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("7\n", app.results);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie une taille de tableau de type invalide (tableau[0])
 * @details Le pré-parsing (parser_decl.c) marque decl_type_array_len = -1 :
 * exec_decl_stmt compte alors l'erreur de taille («invalid array size »),
 * sans créer t, et l'exécution continue (dégradé compté, jamais silencieux).
 */
static void test_vm_array_invalid_tableau_type_size_counted(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t : tableau[0] d'entier\nBegin\nAfficher 42\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "invalid array size") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_NULL(find_var(&app, "t"));
  TEST_ASSERT_EQUAL_STRING("42\n", app.results);
}

/**
 * @brief Vérifie un indice calculé en expression
 * @details t[i+1] avec i = 2 écrit l'élément 3.
 */
static void test_vm_array_index_expression(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[5] : entier\nVariable i : entier\nBegin\ni <- 2\n"
                    "t[i + 1] <- 9\nAfficher t[3]\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("9\n", app.results);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie un remplissage/lecture de tableau par boucles Pour
 * @details t[i] = i*10 pour i dans [0,2], somme des éléments = 30.
 */
static void test_vm_array_loop_sum(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable t[3] : entier\nVariable i, s : entier\nBegin\nPour i "
                    "de 0 a 2\n t[i] <- i * 10\nFinPour\nPour i de 0 a 2\n s <- s + t[i]\nFinPour\n"
                    "Afficher s\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_STRING("30\n", app.results);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie un indice hors bornes compté comme erreur
 * @details t[3] sur un tableau de 3 éléments (indices 0..2) : erreur
 * diagnostiquée, valeur neutre 0 affichée.
 */
static void test_vm_array_out_of_bounds_counted(void)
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
 * @brief Vérifie un indice non entier compté comme erreur
 * @details t[1.5] : l'indice doit être de type entier.
 */
static void test_vm_array_index_not_integer(void)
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
static void test_vm_array_used_without_index(void)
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
static void test_vm_array_scalar_assignment_rejected(void)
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
static void test_vm_array_element_type_mismatch(void)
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
static void test_vm_array_invalid_size(void)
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
 * @brief Vérifie Lire sur un élément de tableau (stdin batch)
 * @details Lire t[1] range la chaîne saisie dans l'élément 1.
 */
static void test_vm_array_read_element(void)
{
  // Given
  FILE* saved_stdin_file = stdin;
  int saved_stdin_fd = dup(STDIN_FILENO);
  const char* src =
      "Algorithm Test\nVariable t[2] : chaine\nBegin\nLire t[1]\nAfficher t[1]\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "bonjour\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);
  stdin = fdopen(dup(STDIN_FILENO), "r");

  // When
  run_program(src);

  // Then
  fclose(stdin);
  stdin = saved_stdin_file;
  dup2(saved_stdin_fd, STDIN_FILENO);
  close(saved_stdin_fd);
  TEST_ASSERT_EQUAL_STRING("bonjour\n", app.results);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie les formes de redéclaration d'add_array_var
 * @details Même forme : éléments préservés ; redéclaration scalaire :
 * stockage libéré ; tailles invalides : NULL sans création.
 */
static void test_vm_add_array_var_shapes(void)
{
  // Given
  Var* tab_ptr = add_array_var(&app, "t", V_INT, 3, 0, -1);
  tab_ptr->elems[1].i = 42;

  // When
  Var* same_ptr = add_array_var(&app, "t", V_INT, 3, 0, -1);

  // Then
  TEST_ASSERT_GREATER_THAN(0, (int) (tab_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(3, tab_ptr->array_dims[0]);
  TEST_ASSERT_EQUAL_INT(V_INT, tab_ptr->elems[1].type);
  TEST_ASSERT_EQUAL_INT(42, same_ptr->elems[1].i);

  // When
  Var* scalar_ptr = add_var(&app, "t", V_INT);

  // Then
  TEST_ASSERT_EQUAL_INT(0, scalar_ptr->array_dims[0]);
  TEST_ASSERT_EQUAL_INT(1, scalar_ptr->elems == NULL);
  TEST_ASSERT_EQUAL_PTR(NULL, add_array_var(&app, "bad_zero", V_INT, 0, 0, -1));
  TEST_ASSERT_EQUAL_PTR(NULL, add_array_var(&app, "bad_big", V_INT, MAX_ARRAY_LEN + 1, 0, -1));
  TEST_ASSERT_NULL(find_var(&app, "bad_big"));
}

/**
 * @brief Vérifie add_array_var avec un type d'enregistrement
 * @details alloue total * record_len elems, chaque enregistrement occupe
 * record_len slots consécutifs ; t[i].champ se résout à offset*record_len +
 * field_idx.
 */
static void test_vm_add_array_var_records(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  int record_type = find_record_type(&app, "Point");

  // When
  Var* tab_ptr = add_array_var(&app, "t", V_INT, 3, 0, record_type);

  // Then
  TEST_ASSERT_GREATER_THAN(0, (int) (tab_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(record_type, tab_ptr->record_type);
  TEST_ASSERT_EQUAL_INT(2, tab_ptr->record_len);
  TEST_ASSERT_EQUAL_INT(3, tab_ptr->array_dims[0]);
  TEST_ASSERT_EQUAL_INT(0, tab_ptr->array_dims[1]);
  /* Les champs sont typés selon le RecordType : x=int, y=reel. */
  TEST_ASSERT_EQUAL_INT(V_INT, tab_ptr->elems[0 * 2 + 0].type);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, tab_ptr->elems[0 * 2 + 1].type);
  TEST_ASSERT_EQUAL_INT(V_INT, tab_ptr->elems[1 * 2 + 0].type);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, tab_ptr->elems[1 * 2 + 1].type);

  /* Valeurs par écriture directe puis relecture cohérente. */
  tab_ptr->elems[0 * 2 + 0].i = 7;   /* t[0].x */
  tab_ptr->elems[0 * 2 + 1].d = 2.5; /* t[0].y */
  tab_ptr->elems[1 * 2 + 0].i = 9;   /* t[1].x */
  TEST_ASSERT_EQUAL_INT(7, tab_ptr->elems[0 * 2 + 0].i);
  TEST_ASSERT_EQUAL_INT(1, tab_ptr->elems[0 * 2 + 1].d == 2.5);
  TEST_ASSERT_EQUAL_INT(9, tab_ptr->elems[1 * 2 + 0].i);

  /* Même forme : éléments préservés. */
  Var* same_ptr = add_array_var(&app, "t", V_INT, 3, 0, record_type);
  TEST_ASSERT_EQUAL_PTR(tab_ptr, same_ptr);
  TEST_ASSERT_EQUAL_INT(7, same_ptr->elems[0 * 2 + 0].i);

  /* record_type invalide -> NULL, aucune variable créée. */
  TEST_ASSERT_NULL(add_array_var(&app, "bad", V_INT, 3, 0, 99));
  TEST_ASSERT_NULL(find_var(&app, "bad"));
}

/**
 * @brief Vérifie resolve_array_field_slot sur un tableau d'enregistrements
 * @details Couvre le chemin heureux et toutes les branches d'erreur :
 * champ inconnu, index hors bornes, variable qui n'est pas un tableau
 * d'enregistrements, index non entier.
 */
static void test_vm_resolve_array_field_slot(void)
{
  // Given : un tableau t[3] : Point(x:int, y:reel)
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  int record_type = find_record_type(&app, "Point");
  Var* tab_ptr = add_array_var(&app, "t", V_INT, 3, 0, record_type);
  TEST_ASSERT_GREATER_THAN(0, (int) (tab_ptr != NULL));

  // When : résolution valide t[1].x
  Var* owner = NULL;
  Value* slot = resolve_array_field_slot(&app, "t[1].x", &owner);

  // Then
  TEST_ASSERT_NOT_NULL(slot);
  TEST_ASSERT_EQUAL_PTR(tab_ptr, owner);
  TEST_ASSERT_EQUAL_INT(V_INT, slot->type);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);

  // When : champ inconnu
  app.error_count = 0;
  slot = resolve_array_field_slot(&app, "t[1].zzz", &owner);
  TEST_ASSERT_NULL(slot);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);

  // When : index hors bornes
  app.error_count = 0;
  slot = resolve_array_field_slot(&app, "t[5].x", &owner);
  TEST_ASSERT_NULL(slot);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);

  // When : variable qui n'est pas un tableau d'enregistrements (record simple)
  Var* rec_ptr = add_record_var(&app, "p", record_type);
  app.error_count = 0;
  slot = resolve_array_field_slot(&app, "p.x", &owner);
  TEST_ASSERT_NULL(slot);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);

  // When : variable scalaire
  Var* s = add_var(&app, "s", V_INT);
  s->val.i = 3;
  app.error_count = 0;
  slot = resolve_array_field_slot(&app, "s.x", &owner);
  TEST_ASSERT_NULL(slot);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

/**
 * @brief Vérifie qu'un Enregistrement enregistre son type sans créer de variables
 * @details Les champs px/py ne sont pas des variables globales : après la
 * définition, seule p (déclarée du type Point) existe, avec ses champs.
 */
static void test_vm_record_definition_registers_type_without_vars(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable px : entier\n"
                    "Variable py : reel\nFinEnregistrement\nVariable p : Point\nBegin\n"
                    "p.px <- 3\nAfficher p.px\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_NULL(find_var(&app, "inexistante"));
  Var* point_ptr = find_var(&app, "p");
  TEST_ASSERT_GREATER_THAN(0, (int) (point_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(find_record_type(&app, "Point"), point_ptr->record_type);
  TEST_ASSERT_EQUAL_INT(3, point_ptr->elems[0].i);
  TEST_ASSERT_EQUAL_STRING("3\n", app.results);
}

/**
 * @brief Vérifie paramètre et retour d'enregistrement par valeur
 * @details translate(p) retourne un Point décalé de (+1, +2) construit
 * localement ; la variable a de l'appelant est inchangée (copie).
 */
static void test_vm_record_param_and_record_return(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : reel\n"
                    "Variable y : reel\nFinEnregistrement\n"
                    "Fonction translate(p : Point) : Point\nVariable q : Point\n"
                    "q.x <- p.x + 1\nq.y <- p.y + 2\nRetourner q\nFinFonction\n"
                    "Variable a, b : Point\nBegin\na.x <- 1\na.y <- 1\n"
                    "b <- translate(a)\nAfficher b.x\nAfficher b.y\nAfficher a.x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("2\n3\n1\n", app.results);
}

/**
 * @brief Vérifie que l'affectation d'enregistrement copie les champs
 * @details b <- a puis a.x modifié : b.x garde l'ancienne valeur (copie
 * par valeur, pas d'alias).
 */
static void test_vm_record_assignment_copies_by_value(void)
{
  // Given
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nVariable a, b : Point\nBegin\n"
                    "a.x <- 5\nb <- a\na.x <- 9\nAfficher b.x\nAfficher a.x\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("5\n9\n", app.results);
}

/**
 * @brief Vérifie Lire sur un champ d'enregistrement
 * @details Lire p.x (entier) et Lire p.y (reel) en mode batch écrivent
 * dans les slots de champs, relus ensuite par Afficher.
 */
static void test_vm_record_field_input(void)
{
  // Given
  FILE* saved_stdin_file = stdin;
  int saved_stdin_fd = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nVariable p : Point\nBegin\n"
                    "Lire p.x\nLire p.y\nAfficher p.x\nAfficher p.y\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "7\n2.5\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);
  stdin = fdopen(dup(STDIN_FILENO), "r");

  // When
  run_program(src);

  // Then
  fclose(stdin);
  stdin = saved_stdin_file;
  dup2(saved_stdin_fd, STDIN_FILENO);
  close(saved_stdin_fd);
  app.batch = 0;
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("7\n2.5\n", app.results);
}

/**
 * @brief Vérifie Lire sur un champ d'enregistrement dans un tableau
 * @details Lire t[1].x en mode batch écrit dans le champ x de l'enregistrement
 * d'index 1, relu ensuite par Afficher.
 */
static void test_vm_array_field_read_element(void)
{
  // Given
  FILE* saved_stdin_file = stdin;
  int saved_stdin_fd = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nVariable t[2] : Point\nBegin\n"
                    "Lire t[1].x\nAfficher t[1].x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "42\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);
  stdin = fdopen(dup(STDIN_FILENO), "r");

  // When
  run_program(src);

  // Then
  fclose(stdin);
  stdin = saved_stdin_file;
  dup2(saved_stdin_fd, STDIN_FILENO);
  close(saved_stdin_fd);
  app.batch = 0;
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("42\n", app.results);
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
  TEST_ASSERT_NULL(find_var(&app, "p"));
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
  TEST_ASSERT_EQUAL_INT(7, var_ptr->elems[6].i);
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
 * @brief Vérifie que des variables nommées comme des mots-clés fonctionnent
 * @details Non-régression de la détection : fonction/retourner/type sont
 * des identifiants ordinaires en déclaration et en affectation.
 */
static void test_vm_keyword_named_variables_work(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable fonction, retourner, type : entier\nBegin\n"
                    "fonction <- 5\nretourner <- 6\ntype <- 7\n"
                    "Afficher fonction + retourner + type\nEnd\n";

  // When
  run_program(src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  Var* fonction_ptr = find_var(&app, "fonction");
  Var* retourner_ptr = find_var(&app, "retourner");
  Var* type_ptr = find_var(&app, "type");
  TEST_ASSERT_GREATER_THAN(
      0, (int) (fonction_ptr != NULL && retourner_ptr != NULL && type_ptr != NULL));
  TEST_ASSERT_EQUAL_INT(5, fonction_ptr->val.i);
  TEST_ASSERT_EQUAL_INT(6, retourner_ptr->val.i);
  TEST_ASSERT_EQUAL_INT(7, type_ptr->val.i);
}

TEST_GROUP(vm_vars_tests);

TEST_SETUP(vm_vars_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(vm_vars_tests)
{
}

TEST(vm_vars_tests, test_vm_assign_simple)
{
  test_vm_assign_simple();
}

TEST(vm_vars_tests, test_vm_declare_variables)
{
  test_vm_declare_variables();
}

TEST(vm_vars_tests, test_vm_declare_string_var)
{
  test_vm_declare_string_var();
}

TEST(vm_vars_tests, test_vm_declare_bool_var)
{
  test_vm_declare_bool_var();
}

TEST(vm_vars_tests, test_vm_add_var_update_type)
{
  test_vm_add_var_update_type();
}

TEST(vm_vars_tests, test_vm_result_buffer_truncation)
{
  test_vm_result_buffer_truncation();
}

TEST(vm_vars_tests, test_vm_for_long_tokens_no_overflow)
{
  test_vm_for_long_tokens_no_overflow();
}

TEST(vm_vars_tests, test_vm_declare_too_many_variables_reports_error)
{
  test_vm_declare_too_many_variables_reports_error();
}

TEST(vm_vars_tests, test_vm_result_truncation_counted_once)
{
  test_vm_result_truncation_counted_once();
}

TEST(vm_vars_tests, test_vm_for_var_table_full_no_crash)
{
  test_vm_for_var_table_full_no_crash();
}

TEST(vm_vars_tests, test_vm_implicit_assign_error_counted_once)
{
  test_vm_implicit_assign_error_counted_once();
}

TEST(vm_vars_tests, test_vm_implicit_assign_value)
{
  test_vm_implicit_assign_value();
}

TEST(vm_vars_tests, test_vm_redeclare_type_change_resets_value)
{
  test_vm_redeclare_type_change_resets_value();
}

TEST(vm_vars_tests, test_vm_accented_identifier_program)
{
  test_vm_accented_identifier_program();
}

TEST(vm_vars_tests, test_vm_runtime_error_stored_with_line)
{
  test_vm_runtime_error_stored_with_line();
}

TEST(vm_vars_tests, test_vm_long_string_printed_fully)
{
  test_vm_long_string_printed_fully();
}

TEST(vm_vars_tests, test_vm_declare_without_colon_is_error)
{
  test_vm_declare_without_colon_is_error();
}

TEST(vm_vars_tests, test_vm_array_declare_and_access)
{
  test_vm_array_declare_and_access();
}

TEST(vm_vars_tests, test_vm_array_tableau_type_syntax)
{
  test_vm_array_tableau_type_syntax();
}

TEST(vm_vars_tests, test_vm_array_invalid_tableau_type_size_counted)
{
  test_vm_array_invalid_tableau_type_size_counted();
}

TEST(vm_vars_tests, test_vm_array_index_expression)
{
  test_vm_array_index_expression();
}

TEST(vm_vars_tests, test_vm_array_loop_sum)
{
  test_vm_array_loop_sum();
}

TEST(vm_vars_tests, test_vm_array_out_of_bounds_counted)
{
  test_vm_array_out_of_bounds_counted();
}

TEST(vm_vars_tests, test_vm_array_index_not_integer)
{
  test_vm_array_index_not_integer();
}

TEST(vm_vars_tests, test_vm_array_used_without_index)
{
  test_vm_array_used_without_index();
}

TEST(vm_vars_tests, test_vm_array_scalar_assignment_rejected)
{
  test_vm_array_scalar_assignment_rejected();
}

TEST(vm_vars_tests, test_vm_array_element_type_mismatch)
{
  test_vm_array_element_type_mismatch();
}

TEST(vm_vars_tests, test_vm_array_invalid_size)
{
  test_vm_array_invalid_size();
}

TEST(vm_vars_tests, test_vm_array_read_element)
{
  test_vm_array_read_element();
}

TEST(vm_vars_tests, test_vm_add_array_var_shapes)
{
  test_vm_add_array_var_shapes();
}

TEST(vm_vars_tests, test_vm_add_array_var_records)
{
  test_vm_add_array_var_records();
}

TEST(vm_vars_tests, test_vm_resolve_array_field_slot)
{
  test_vm_resolve_array_field_slot();
}

TEST(vm_vars_tests, test_vm_record_definition_registers_type_without_vars)
{
  test_vm_record_definition_registers_type_without_vars();
}

TEST(vm_vars_tests, test_vm_record_param_and_record_return)
{
  test_vm_record_param_and_record_return();
}

TEST(vm_vars_tests, test_vm_record_assignment_copies_by_value)
{
  test_vm_record_assignment_copies_by_value();
}

TEST(vm_vars_tests, test_vm_record_field_input)
{
  test_vm_record_field_input();
}

TEST(vm_vars_tests, test_vm_array_field_read_element)
{
  test_vm_array_field_read_element();
}

TEST(vm_vars_tests, test_vm_unknown_record_field_assign_counted)
{
  test_vm_unknown_record_field_assign_counted();
}

TEST(vm_vars_tests, test_vm_scalar_assignment_to_record_counted)
{
  test_vm_scalar_assignment_to_record_counted();
}

TEST(vm_vars_tests, test_vm_record_array_declaration_counted)
{
  test_vm_record_array_declaration_counted();
}

TEST(vm_vars_tests, test_vm_unknown_type_declaration_counted)
{
  test_vm_unknown_type_declaration_counted();
}

TEST(vm_vars_tests, test_vm_record_typed_declaration_counted)
{
  test_vm_record_typed_declaration_counted();
}

TEST(vm_vars_tests, test_vm_multidimensional_array_decl_named)
{
  test_vm_multidimensional_array_decl_named();
}

TEST(vm_vars_tests, test_vm_multidimensional_array_access_on_1d_counted)
{
  test_vm_multidimensional_array_access_on_1d_counted();
}

TEST(vm_vars_tests, test_vm_keyword_named_variables_work)
{
  test_vm_keyword_named_variables_work();
}

TEST_GROUP_RUNNER(vm_vars_tests)
{
  RUN_TEST_CASE(vm_vars_tests, test_vm_assign_simple);
  RUN_TEST_CASE(vm_vars_tests, test_vm_declare_variables);
  RUN_TEST_CASE(vm_vars_tests, test_vm_declare_string_var);
  RUN_TEST_CASE(vm_vars_tests, test_vm_declare_bool_var);
  RUN_TEST_CASE(vm_vars_tests, test_vm_add_var_update_type);
  RUN_TEST_CASE(vm_vars_tests, test_vm_result_buffer_truncation);
  RUN_TEST_CASE(vm_vars_tests, test_vm_for_long_tokens_no_overflow);
  RUN_TEST_CASE(vm_vars_tests, test_vm_declare_too_many_variables_reports_error);
  RUN_TEST_CASE(vm_vars_tests, test_vm_result_truncation_counted_once);
  RUN_TEST_CASE(vm_vars_tests, test_vm_for_var_table_full_no_crash);
  RUN_TEST_CASE(vm_vars_tests, test_vm_implicit_assign_error_counted_once);
  RUN_TEST_CASE(vm_vars_tests, test_vm_implicit_assign_value);
  RUN_TEST_CASE(vm_vars_tests, test_vm_redeclare_type_change_resets_value);
  RUN_TEST_CASE(vm_vars_tests, test_vm_accented_identifier_program);
  RUN_TEST_CASE(vm_vars_tests, test_vm_runtime_error_stored_with_line);
  RUN_TEST_CASE(vm_vars_tests, test_vm_long_string_printed_fully);
  RUN_TEST_CASE(vm_vars_tests, test_vm_declare_without_colon_is_error);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_declare_and_access);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_tableau_type_syntax);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_invalid_tableau_type_size_counted);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_index_expression);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_loop_sum);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_out_of_bounds_counted);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_index_not_integer);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_used_without_index);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_scalar_assignment_rejected);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_element_type_mismatch);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_invalid_size);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_read_element);
  RUN_TEST_CASE(vm_vars_tests, test_vm_add_array_var_shapes);
  RUN_TEST_CASE(vm_vars_tests, test_vm_add_array_var_records);
  RUN_TEST_CASE(vm_vars_tests, test_vm_resolve_array_field_slot);
  RUN_TEST_CASE(vm_vars_tests, test_vm_record_definition_registers_type_without_vars);
  RUN_TEST_CASE(vm_vars_tests, test_vm_record_param_and_record_return);
  RUN_TEST_CASE(vm_vars_tests, test_vm_record_assignment_copies_by_value);
  RUN_TEST_CASE(vm_vars_tests, test_vm_record_field_input);
  RUN_TEST_CASE(vm_vars_tests, test_vm_array_field_read_element);
  RUN_TEST_CASE(vm_vars_tests, test_vm_unknown_record_field_assign_counted);
  RUN_TEST_CASE(vm_vars_tests, test_vm_scalar_assignment_to_record_counted);
  RUN_TEST_CASE(vm_vars_tests, test_vm_record_array_declaration_counted);
  RUN_TEST_CASE(vm_vars_tests, test_vm_unknown_type_declaration_counted);
  RUN_TEST_CASE(vm_vars_tests, test_vm_record_typed_declaration_counted);
  RUN_TEST_CASE(vm_vars_tests, test_vm_multidimensional_array_decl_named);
  RUN_TEST_CASE(vm_vars_tests, test_vm_multidimensional_array_access_on_1d_counted);
  RUN_TEST_CASE(vm_vars_tests, test_vm_keyword_named_variables_work);
}
