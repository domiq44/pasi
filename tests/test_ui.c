/**
 * @file test_ui.c
 * @brief Tests unitaires pour le module d'interface utilisateur (ui.c)
 * @details Couvre les fonctions de dessin et la coloration syntaxique
 */
#include "support/test_common.h"

static Config cfg;

/* Indique si un terminal est disponible pour exercer le dessin ncurses.
 * Sans terminal (CI sans PTY, make sanitize/tsan), initscr() echoue et
 * les tests de dessin sont sautes plutot que d'echec ou de blocage. */
static int test_ui_supported(void)
{
  return isatty(fileno(stdin)) != 0;
}

/* Prototypes : definies plus bas dans ce fichier, utilisees par
 * test_draw_help_no_crash qui les appelle avant leur declaration. */
static WINDOW* test_begin_window24(const char** saved_term, bool* screen_ok);
static void test_end_window24(WINDOW* win, const char* saved_term, int screen_ok);

static void test_reset(void)
{
  memset(&cfg, 0, sizeof(Config));
  config_defaults(&cfg);
}

static void test_draw_code_no_crash(void)
{
  // Sans terminal, le dessin ncurses ne peut pas s'exercer.
  if (!test_ui_supported())
  {
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  // Given
  test_reset();
  app.ncode = 2;
  strcpy(app.code_lines[0], "Variable x <- 10");
  strcpy(app.code_lines[1], "Afficher x");
  app.nstmts = 1;
  app.pc = 0;

  WINDOW* win = newwin(10, 40, 0, 0);
  // If ncurses not initialized, win will be NULL - that's OK, function shouldn't crash
  if (win)
  {
    draw_code(win, &app, 0, true, -1, -1, NULL);
    delwin(win);
  }
  else
  {
    // Test with NULL window - function should handle gracefully
    draw_code(NULL, &app, 0, true, -1, -1, NULL);
  }
}

static void test_draw_vars_no_crash(void)
{
  if (!test_ui_supported())
  {
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  // Given
  test_reset();
  app.nvars = 2;
  strcpy(app.vars[0].name, "x");
  app.vars[0].type = V_INT;
  app.vars[0].val.i = 42;
  app.vars[0].defined = 1;
  strcpy(app.vars[1].name, "y");
  app.vars[1].type = V_STR;
  strcpy(app.vars[1].val.s, "hello");
  app.vars[1].defined = 1;

  WINDOW* win = newwin(10, 30, 0, 0);
  if (win)
  {
    draw_vars(win, &app, 0, true, -1, -1, 0);
    delwin(win);
  }
  else
  {
    draw_vars(NULL, &app, 0, true, -1, -1, 0);
  }
}

static void test_draw_results_no_crash(void)
{
  if (!test_ui_supported())
  {
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  // Given
  test_reset();
  strcpy(app.results, "Resultat: 42\nFin");

  WINDOW* win = newwin(5, 40, 0, 0);
  if (win)
  {
    draw_results(win, &app, 0, true, -1, -1, 0);
    delwin(win);
  }
  else
  {
    draw_results(NULL, &app, 0, true, -1, -1, 0);
  }
}

static void test_draw_status_no_crash(void)
{
  if (!test_ui_supported())
  {
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  // Given
  test_reset();
  app.pc = 0;
  app.nstmts = 5;
  app.strict_vars = 0;

  WINDOW* win = newwin(1, 80, 0, 0);
  if (win)
  {
    draw_status(win, &app, 100, 80, FOCUS_CODE, 0);
    delwin(win);
  }
  else
  {
    draw_status(NULL, &app, 100, 80, FOCUS_CODE, 0);
  }
}

static void test_draw_help_no_crash(void)
{
  // Given
  test_reset();
  config_defaults(&cfg);

  // Sans terminal, draw_help() appelle wgetch() : on saute le test pour eviter le blocage.
  if (!test_ui_supported())
  {
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }

  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* parent = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !parent)
  {
    test_end_window24(parent, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (parent)
  {
    draw_help(parent, 80, 24, &cfg);
    delwin(parent);
  }
  test_end_window24(parent, saved_term, screen_ok);
}

/**
 * @brief Vérifie l'affichage du statut quand des erreurs sont comptées
 * @details Avec error_count > 0 et un diagnostic stocké, draw_status doit
 * composer la partie ERR/last sans crasher, y compris en fenêtre étroite.
 */
static void test_draw_status_with_errors_no_crash(void)
{
  if (!test_ui_supported())
  {
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  // Given
  test_reset();
  app.pc = 0;
  app.nstmts = 5;
  app.error_count = 2;
  app.current_src_line = 3;
  app_record_error(&app, "type error: division by zero");

  // When / Then (no crash expected, on a wide then a narrow window)
  WINDOW* win = newwin(1, 80, 0, 0);
  if (win)
  {
    draw_status(win, &app, 100, 80, FOCUS_CODE, 0);
    delwin(win);
  }
  WINDOW* narrow = newwin(1, 20, 1, 0);
  if (narrow)
  {
    draw_status(narrow, &app, 100, 20, FOCUS_CODE, 0);
    delwin(narrow);
  }
}

/**
 * @brief Vérifie les gardes NULL des fonctions de dessin
 * @details Une fenêtre NULL (terminal minuscule, newwin en échec) ou une
 * aide sans parent ne doivent pas planter : les draw_* retournent tôt.
 */
static void test_draw_null_window_no_crash(void)
{
  // Given
  test_reset();

  // When / Then (no crash expected)
  draw_code(NULL, &app, 0, true, -1, -1, NULL);
  draw_vars(NULL, &app, 0, true, -1, -1, 0);
  draw_results(NULL, &app, 0, true, -1, -1, 0);
  draw_status(NULL, &app, 100, 80, FOCUS_CODE, 0);
  draw_help(NULL, 80, 24, &cfg);
  TEST_ASSERT_EQUAL_INT(1, 1);
}

/**
 * @brief Vérifie le comptage de lignes des résultats pour le scroll UI
 * @details ui_count_result_lines remplace les comptages strtok copiés-collés
 * de ui_event (qui sous-comptaient d'une ligne) : cas vide, final ou non.
 */
/**
 * @brief Vérifie le dessin du panneau variables avec un tableau
 * @details La branche tableau de draw_vars (éléments formatés) ne doit pas
 * planter et le tableau reste une seule ligne du panneau.
 */
static void test_draw_vars_with_array_no_crash(void)
{
  // Given
  test_reset();
  Var* tab_ptr = add_array_var(&app, "t", V_INT, 3, 0);
  tab_ptr->elems[1].i = 42;

  // When
  WINDOW* win = newwin(10, 30, 0, 0);
  if (win)
  {
    draw_vars(win, &app, 0, true, -1, -1, 0);
    delwin(win);
  }

  // Then
  TEST_ASSERT_EQUAL_INT(3, tab_ptr->array_dims[0]);
  TEST_ASSERT_EQUAL_INT(42, tab_ptr->elems[1].i);
}

/* Ouvre une fenetre 6x24 pour les TU de dessin : TERM force le temps du
 * TU (initscr tue le processus si le type de terminal de l'environnement
 * est inconnu), restaure par test_end_window24. Sans terminal, retourne
 * NULL et screen_ok = false pour que l'appelant saute le test. */
static WINDOW* test_begin_window24(const char** saved_term, bool* screen_ok)
{
  *screen_ok = test_ui_supported();
  if (!*screen_ok)
  {
    *saved_term = NULL;
    return NULL;
  }
  *saved_term = getenv("TERM");
  setenv("TERM", "xterm", 1);
  *screen_ok = initscr() != NULL;
  return *screen_ok ? newwin(6, 24, 0, 0) : NULL;
}

static void test_end_window24(WINDOW* win, const char* saved_term, int screen_ok)
{
  if (win)
  {
    delwin(win);
  }
  if (screen_ok)
  {
    endwin();
  }
  if (saved_term)
  {
    setenv("TERM", saved_term, 1);
  }
  else
  {
    unsetenv("TERM");
  }
}

/* Relit une ligne de la fenetre 24 cellules en caracteres nus (A_CHARTEXT). */
static void read_window_row24(WINDOW* win, int y_pos, char* row_out)
{
  for (int col = 0; col < 24; col++)
  {
    row_out[col] = (char) (mvwinch(win, y_pos, col) & A_CHARTEXT);
  }
  row_out[24] = '\0';
}

/* Programme commun aux TU Variables longs : un enregistrement Etudiant
 * dont la ligne formatee depasse la largeur d'une fenetre 24 colonnes. */
static const char* long_record_src(void)
{
  return "Algorithm Test\nType Etudiant est Enregistrement\n"
         "Variable nom : chaine\nVariable age : entier\nVariable moyenne : reel\n"
         "FinEnregistrement\nVariable e : Etudiant\nBegin\n"
         "e.nom <- \"Alice\"\ne.age <- 20\ne.moyenne <- 14.5\nEnd\n";
}

static void run_long_record_program(void)
{
  test_reset();
  parse_program(&app, long_record_src());
  reset_exec(&app);
  while (app.running)
  {
    step_one(&app);
  }
  TEST_ASSERT_NOT_NULL(find_var(&app, "e"));
}

/**
 * @brief Vérifie la troncature d'une ligne trop longue du panneau Variables
 * @details Un enregistrement formaté qui dépasse la largeur de la fenêtre
 * est tronqué avec "..." sur sa ligne, sans reboucler sur la suivante
 * (bordure droite intacte, ligne suivante vide).
 */
static void test_draw_vars_truncates_long_record_line(void)
{
  // Given
  run_long_record_program();

  // When
  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* win = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !win)
  {
    test_end_window24(win, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (win)
  {
    draw_vars(win, &app, 0, false, -1, -1, 0);
    char row1[25];
    char row2[25];
    read_window_row24(win, 1, row1);
    read_window_row24(win, 2, row2);

    // Then
    TEST_ASSERT_EQUAL_INT((char) (ACS_VLINE & A_CHARTEXT), row1[23]);
    TEST_ASSERT_NOT_NULL(strstr(row1, "..."));
    TEST_ASSERT_EQUAL_INT(' ', row2[1]);
    TEST_ASSERT_EQUAL_INT(' ', row2[22]);
  }
  test_end_window24(win, saved_term, screen_ok);
}

/**
 * @brief Vérifie le wrap d'une ligne trop longue du panneau Variables
 * @details Meme enregistrement, wrap active : la ligne se poursuit sur les
 * lignes suivantes préfixées "> " (même variable), bordures intactes, et
 * la ligne de continuation reçoit aussi l'attribut inverse du curseur.
 */
static void test_draw_vars_wraps_long_record_line(void)
{
  // Given
  run_long_record_program();

  // When
  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* win = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !win)
  {
    test_end_window24(win, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (win)
  {
    draw_vars(win, &app, 0, true, -1, -1, 1);
    char row1[25];
    char row2[25];
    char row3[25];
    char row4[25];
    read_window_row24(win, 1, row1);
    read_window_row24(win, 2, row2);
    read_window_row24(win, 3, row3);
    read_window_row24(win, 4, row4);

    // Then : 1re ligne sans marqueur ni troncature, suites marquées "> "
    TEST_ASSERT_EQUAL_INT('e', row1[1]);
    TEST_ASSERT_NOT_NULL(strstr(row1, "{nom=Ali"));
    TEST_ASSERT_NULL(strstr(row1, "..."));
    TEST_ASSERT_EQUAL_INT('>', row2[1]);
    TEST_ASSERT_EQUAL_INT(' ', row2[2]);
    TEST_ASSERT_NOT_NULL(strstr(row2, "e, age=20, moyenne=1"));
    TEST_ASSERT_EQUAL_INT((char) (ACS_VLINE & A_CHARTEXT), row2[23]);
    TEST_ASSERT_EQUAL_INT(1, (mvwinch(win, 2, 1) & A_REVERSE) != 0);
    TEST_ASSERT_EQUAL_INT('>', row3[1]);
    TEST_ASSERT_NOT_NULL(strstr(row3, "4.5}"));
    TEST_ASSERT_EQUAL_INT(' ', row4[1]);
  }
  test_end_window24(win, saved_term, screen_ok);
}

/**
 * @brief Vérifie le wrap d'une longue ligne du panneau Résultats
 * @details Une sortie Afficher plus large que la fenêtre se poursuit sur
 * les lignes suivantes préfixées "> " (attribut inverse du curseur aussi
 * sur la continuation), puis la ligne courte suivante reprend son rang.
 */
static void test_draw_results_wraps_long_line(void)
{
  // Given
  test_reset();
  char long_value[64];
  memset(long_value, 'a', 50);
  long_value[50] = '\0';
  snprintf(app.results, sizeof(app.results), "valeur=%s\ncourt\n", long_value);

  // When
  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* win = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !win)
  {
    test_end_window24(win, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (win)
  {
    draw_results(win, &app, 0, true, -1, -1, 1);
    char row1[25];
    char row2[25];
    char row3[25];
    char row4[25];
    read_window_row24(win, 1, row1);
    read_window_row24(win, 2, row2);
    read_window_row24(win, 3, row3);
    read_window_row24(win, 4, row4);

    // Then
    TEST_ASSERT_EQUAL_INT('v', row1[1]);
    TEST_ASSERT_NOT_NULL(strstr(row1, "valeur=aaaaaaaaaa"));
    TEST_ASSERT_EQUAL_INT('>', row2[1]);
    TEST_ASSERT_EQUAL_INT(' ', row2[2]);
    TEST_ASSERT_EQUAL_INT((char) (ACS_VLINE & A_CHARTEXT), row2[23]);
    TEST_ASSERT_EQUAL_INT(1, (mvwinch(win, 2, 1) & A_REVERSE) != 0);
    TEST_ASSERT_EQUAL_INT('>', row3[1]);
    TEST_ASSERT_NOT_NULL(strstr(row3, "aaaaaaaaaa"));
    TEST_ASSERT_EQUAL_INT('c', row4[1]);
    TEST_ASSERT_NOT_NULL(strstr(row4, "court"));
  }
  test_end_window24(win, saved_term, screen_ok);
}

/**
 * @brief Vérifie la coloration des mots-clés de routines (categorie 1)
 * @details Fonction/Procedure (FR/EN, accents et casse) et leurs fermants,
 * plus Retourner/Return, sont des mots-cles meme si l'execution les
 * compte comme non supportes : les exemples data/33 a 50 sont colores.
 */
static void test_ui_highlight_routine_keywords(void)
{
  // Given / When / Then
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("Fonction"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("FONCTION"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("Function"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("Procedure"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("procédure"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("PROCÉDURE"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("FinFonction"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("FinProcedure"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("EndFunction"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("EndProcedure"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("Retourner"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("Return"));
}

/**
 * @brief Vérifie la coloration des mots-clés d'enregistrements (categorie 1)
 * @details Enregistrement/Record, Type et leurs fermants sont des
 * mots-cles ; un nom de type defini par l'utilisateur (Point) reste un
 * identifiant ordinaire (categorie 0), faute de table des types en UI.
 */
static void test_ui_highlight_record_keywords(void)
{
  // Given / When / Then
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("Enregistrement"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("Record"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("FinEnregistrement"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("EndRecord"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("Type"));
  TEST_ASSERT_EQUAL_INT(1, ui_highlight_token("FinProcédure"));
  TEST_ASSERT_EQUAL_INT(0, ui_highlight_token("Point"));
}

/**
 * @brief Vérifie les autres categories de coloration et les replis
 * @details Types (formes accentuees comprises), booleens et builtins
 * existants inchanges ; variable ordinaire, chaine vide et NULL en 0.
 */
static void test_ui_highlight_types_and_fallback(void)
{
  // Given / When / Then
  TEST_ASSERT_EQUAL_INT(2, ui_highlight_token("entier"));
  TEST_ASSERT_EQUAL_INT(2, ui_highlight_token("réel"));
  TEST_ASSERT_EQUAL_INT(2, ui_highlight_token("RÉEL"));
  TEST_ASSERT_EQUAL_INT(2, ui_highlight_token("chaîne"));
  TEST_ASSERT_EQUAL_INT(2, ui_highlight_token("booléen"));
  TEST_ASSERT_EQUAL_INT(2, ui_highlight_token("double"));
  TEST_ASSERT_EQUAL_INT(3, ui_highlight_token("Vrai"));
  TEST_ASSERT_EQUAL_INT(4, ui_highlight_token("et"));
  TEST_ASSERT_EQUAL_INT(0, ui_highlight_token("maVariable"));
  TEST_ASSERT_EQUAL_INT(0, ui_highlight_token("fonctionner"));
  TEST_ASSERT_EQUAL_INT(0, ui_highlight_token(""));
  TEST_ASSERT_EQUAL_INT(0, ui_highlight_token(NULL));
}

/**
 * @brief Vérifie le marqueur de point d'arret du panneau Code
 * @details draw_code dessine 'B' en colonne 1 sur la seule ligne source
 * marquee (et un espace ailleurs) ; breakpoints NULL = aucun marqueur.
 */
static void test_draw_code_breakpoint_marker(void)
{
  // Given : deux instructions de lignes sources 10 et 20, arret pose en 20
  test_reset();
  app.nstmts = 2;
  app.pc = 0;
  strcpy(app.stmts[0].raw, "Debut");
  app.stmts[0].src_line = 10;
  strcpy(app.stmts[1].raw, "Afficher 1");
  app.stmts[1].src_line = 20;
  unsigned char breakpoints[MAX_LINES + 2];
  memset(breakpoints, 0, sizeof(breakpoints));
  TEST_ASSERT_EQUAL_INT(1, ui_breakpoint_toggle(breakpoints, MAX_LINES, 20));

  // When
  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* win = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !win)
  {
    test_end_window24(win, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (win)
  {
    char row1[25];
    char row2[25];
    draw_code(win, &app, 0, false, -1, -1, breakpoints);
    read_window_row24(win, 1, row1);
    read_window_row24(win, 2, row2);
    // Then : ligne 1 (y=1) PC='>' col 1, ligne 2 (y=2) breakpoint='B' col 2
    TEST_ASSERT_EQUAL_INT('>', row1[1]);
    TEST_ASSERT_EQUAL_INT('B', row2[2]);
    TEST_ASSERT_NOT_NULL(strstr(row2, "Afficher 1"));
  }
  test_end_window24(win, saved_term, screen_ok);
}

/**
 * @brief Vérifie le surbrillance des lignes sélectionnées dans draw_code
 * @details Les lignes comprises dans [sel_start, sel_end] sont dessinées
 * avec l'attribut A_REVERSE (vidéo inverse).
 */
static void test_draw_code_with_selection(void)
{
  // Given : trois instructions, sélection sur la ligne 2 (index 1)
  test_reset();
  app.nstmts = 3;
  app.pc = -1;
  strcpy(app.stmts[0].raw, "Debut");
  app.stmts[0].src_line = 1;
  strcpy(app.stmts[1].raw, "x <- 5");
  app.stmts[1].src_line = 2;
  strcpy(app.stmts[2].raw, "Afficher x");
  app.stmts[2].src_line = 3;

  // When
  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* win = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !win)
  {
    test_end_window24(win, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (win)
  {
    draw_code(win, &app, 0, true, 1, 1, NULL);
    // Then : ligne y=2 (index 1) en reverse sur le texte (col 8), ligne y=1 et y=3 non
    TEST_ASSERT_EQUAL_INT(1, (mvwinch(win, 2, 8) & A_REVERSE) != 0);
    TEST_ASSERT_EQUAL_INT(0, (mvwinch(win, 1, 8) & A_REVERSE));
    TEST_ASSERT_EQUAL_INT(0, (mvwinch(win, 3, 8) & A_REVERSE));
  }
  test_end_window24(win, saved_term, screen_ok);
}

/**
 * @brief Vérifie le marqueur PC et le point d'arret combinés dans draw_code
 * @details La ligne PC reçoit '>' en colonne 0 et A_REVERSE ; le breakpoint
 * reçoit 'B' en colonne 1. Quand PC == breakpoint, les deux s'affichent.
 */
static void test_draw_code_with_pc_and_breakpoint(void)
{
  // Given : une seule instruction, PC=0, breakpoint sur ligne source 1
  test_reset();
  app.nstmts = 1;
  app.pc = 0;
  strcpy(app.stmts[0].raw, "Debut");
  app.stmts[0].src_line = 1;
  unsigned char breakpoints[MAX_LINES + 2];
  memset(breakpoints, 0, sizeof(breakpoints));
  TEST_ASSERT_EQUAL_INT(1, ui_breakpoint_toggle(breakpoints, MAX_LINES, 1));

  // When
  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* win = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !win)
  {
    test_end_window24(win, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (win)
  {
    draw_code(win, &app, 0, false, -1, -1, breakpoints);
    char row1[25];
    read_window_row24(win, 1, row1);
    // Then : colonne 1 = '>', colonne 2 = 'B', texte présent
    TEST_ASSERT_EQUAL_INT('>', row1[1]);
    TEST_ASSERT_EQUAL_INT('B', row1[2]);
    TEST_ASSERT_NOT_NULL(strstr(row1, "Debut"));
    TEST_ASSERT_EQUAL_INT(1, (mvwinch(win, 1, 1) & A_REVERSE) != 0);
  }
  test_end_window24(win, saved_term, screen_ok);
}

/**
 * @brief Vérifie le préfixe de frame [fN] dans draw_vars pour une variable locale
 * @details Une variable située dans une frame d'appel (frame_depth >= 0)
 * reçoit le préfixe "[fN+1] " devant son nom.
 */
static void test_draw_vars_with_frame_depth(void)
{
  // Given : 2 frames, globals en dessous (base 0), locaux au-dessus (base 1)
  test_reset();
  app.nframes = 2;
  app.frame_bases[0] = 0;
  app.frame_bases[1] = 1;
  app.nvars = 2;
  /* var 0 : globale (index 0, sous frame_bases[1]) -> pas de préfixe */
  strcpy(app.vars[0].name, "g");
  app.vars[0].type = V_INT;
  app.vars[0].val.i = 10;
  app.vars[0].defined = 1;
  /* var 1 : locale dans frame 1 (index 1 >= frame_bases[1]) -> préfixe [f2] */
  strcpy(app.vars[1].name, "l");
  app.vars[1].type = V_INT;
  app.vars[1].val.i = 20;
  app.vars[1].defined = 1;

  // When
  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* win = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !win)
  {
    test_end_window24(win, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (win)
  {
    draw_vars(win, &app, 0, false, -1, -1, 0);
    char row1[25];
    char row2[25];
    read_window_row24(win, 1, row1);
    read_window_row24(win, 2, row2);
    // Then : ligne 1 avec préfixe [f1] (frame 0), ligne 2 avec [f2] (frame 1)
    TEST_ASSERT_NOT_NULL(strstr(row1, "[f1] g = 10"));
    TEST_ASSERT_NOT_NULL(strstr(row2, "[f2] l = 20"));
  }
  test_end_window24(win, saved_term, screen_ok);
}

/**
 * @brief Vérifie le surbrillance des lignes sélectionnées dans draw_vars
 * @details La variable comprise dans [sel_start, sel_end] est dessinée
 * avec l'attribut A_REVERSE.
 */
static void test_draw_vars_with_selection(void)
{
  // Given : deux variables, sélection sur la seconde (index 1)
  test_reset();
  app.nvars = 2;
  strcpy(app.vars[0].name, "a");
  app.vars[0].type = V_INT;
  app.vars[0].val.i = 1;
  app.vars[0].defined = 1;
  strcpy(app.vars[1].name, "b");
  app.vars[1].type = V_INT;
  app.vars[1].val.i = 2;
  app.vars[1].defined = 1;

  // When
  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* win = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !win)
  {
    test_end_window24(win, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (win)
  {
    draw_vars(win, &app, 0, true, 1, 1, 0);
    // Then : ligne y=2 (index 1) en reverse, ligne y=1 non
    TEST_ASSERT_EQUAL_INT(1, (mvwinch(win, 2, 1) & A_REVERSE) != 0);
    TEST_ASSERT_EQUAL_INT(0, (mvwinch(win, 1, 1) & A_REVERSE));
  }
  test_end_window24(win, saved_term, screen_ok);
}

/**
 * @brief Vérifie le surbrillance des lignes sélectionnées dans draw_results
 * @details Le résultat compris dans [sel_start, sel_end] est dessiné
 * avec l'attribut A_REVERSE.
 */
static void test_draw_results_with_selection(void)
{
  // Given : deux résultats, sélection sur le second (index 1)
  test_reset();
  strcpy(app.results, "premier\nsecond\n");

  // When
  const char* saved_term = NULL;
  bool screen_ok = false;
  WINDOW* win = test_begin_window24(&saved_term, &screen_ok);
  if (!screen_ok || !win)
  {
    test_end_window24(win, saved_term, screen_ok);
    TEST_ASSERT_EQUAL_INT(1, 1);
    return;
  }
  if (win)
  {
    draw_results(win, &app, 0, true, 1, 1, 0);
    // Then : ligne y=2 (index 1) en reverse, ligne y=1 non
    TEST_ASSERT_EQUAL_INT(1, (mvwinch(win, 2, 1) & A_REVERSE) != 0);
    TEST_ASSERT_EQUAL_INT(0, (mvwinch(win, 1, 1) & A_REVERSE));
  }
  test_end_window24(win, saved_term, screen_ok);
}

TEST_GROUP(ui_tests);

TEST_SETUP(ui_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(ui_tests)
{
}

TEST(ui_tests, test_draw_code_no_crash)
{
  test_draw_code_no_crash();
}

TEST(ui_tests, test_draw_vars_no_crash)
{
  test_draw_vars_no_crash();
}

TEST(ui_tests, test_draw_results_no_crash)
{
  test_draw_results_no_crash();
}

TEST(ui_tests, test_draw_status_no_crash)
{
  test_draw_status_no_crash();
}

TEST(ui_tests, test_draw_help_no_crash)
{
  test_draw_help_no_crash();
}

TEST(ui_tests, test_draw_status_with_errors_no_crash)
{
  test_draw_status_with_errors_no_crash();
}

TEST(ui_tests, test_draw_null_window_no_crash)
{
  test_draw_null_window_no_crash();
}

TEST(ui_tests, test_draw_vars_with_array_no_crash)
{
  test_draw_vars_with_array_no_crash();
}

TEST(ui_tests, test_draw_vars_truncates_long_record_line)
{
  test_draw_vars_truncates_long_record_line();
}

TEST(ui_tests, test_draw_vars_wraps_long_record_line)
{
  test_draw_vars_wraps_long_record_line();
}

TEST(ui_tests, test_draw_results_wraps_long_line)
{
  test_draw_results_wraps_long_line();
}

TEST(ui_tests, test_ui_highlight_routine_keywords)
{
  test_ui_highlight_routine_keywords();
}

TEST(ui_tests, test_ui_highlight_record_keywords)
{
  test_ui_highlight_record_keywords();
}

TEST(ui_tests, test_ui_highlight_types_and_fallback)
{
  test_ui_highlight_types_and_fallback();
}

TEST(ui_tests, test_draw_code_breakpoint_marker)
{
  test_draw_code_breakpoint_marker();
}

TEST(ui_tests, test_draw_code_with_selection)
{
  test_draw_code_with_selection();
}

TEST(ui_tests, test_draw_code_with_pc_and_breakpoint)
{
  test_draw_code_with_pc_and_breakpoint();
}

TEST(ui_tests, test_draw_vars_with_frame_depth)
{
  test_draw_vars_with_frame_depth();
}

TEST(ui_tests, test_draw_vars_with_selection)
{
  test_draw_vars_with_selection();
}

TEST(ui_tests, test_draw_results_with_selection)
{
  test_draw_results_with_selection();
}

TEST_GROUP_RUNNER(ui_tests)
{
  RUN_TEST_CASE(ui_tests, test_draw_code_no_crash);
  RUN_TEST_CASE(ui_tests, test_draw_vars_no_crash);
  RUN_TEST_CASE(ui_tests, test_draw_results_no_crash);
  RUN_TEST_CASE(ui_tests, test_draw_status_no_crash);
  RUN_TEST_CASE(ui_tests, test_draw_help_no_crash);
  RUN_TEST_CASE(ui_tests, test_draw_status_with_errors_no_crash);
  RUN_TEST_CASE(ui_tests, test_draw_null_window_no_crash);
  RUN_TEST_CASE(ui_tests, test_draw_vars_with_array_no_crash);
  RUN_TEST_CASE(ui_tests, test_draw_vars_truncates_long_record_line);
  RUN_TEST_CASE(ui_tests, test_draw_vars_wraps_long_record_line);
  RUN_TEST_CASE(ui_tests, test_draw_results_wraps_long_line);
  RUN_TEST_CASE(ui_tests, test_ui_highlight_routine_keywords);
  RUN_TEST_CASE(ui_tests, test_ui_highlight_record_keywords);
  RUN_TEST_CASE(ui_tests, test_ui_highlight_types_and_fallback);
  RUN_TEST_CASE(ui_tests, test_draw_code_breakpoint_marker);
  RUN_TEST_CASE(ui_tests, test_draw_code_with_selection);
  RUN_TEST_CASE(ui_tests, test_draw_code_with_pc_and_breakpoint);
  RUN_TEST_CASE(ui_tests, test_draw_vars_with_frame_depth);
  RUN_TEST_CASE(ui_tests, test_draw_vars_with_selection);
  RUN_TEST_CASE(ui_tests, test_draw_results_with_selection);
}
