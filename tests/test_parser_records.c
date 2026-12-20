/**
 * @file test_parser_records.c
 * @brief Tests unitaires pour le parsing d'enregistrements (parser_records.c)
 */
#include "support/test_common.h"

/**
 * @brief Vérifie l'extraction du nom de type depuis Enregistrement
 */
static void test_parse_record_header_name_enregistrement(void)
{
  char name[64];
  int ok = parse_record_header_name(&app, "Enregistrement Point", name, sizeof(name));
  TEST_ASSERT_EQUAL_INT(1, ok);
  TEST_ASSERT_EQUAL_STRING("Point", name);
}

/**
 * @brief Vérifie l'extraction du nom de type depuis Record
 */
static void test_parse_record_header_name_record(void)
{
  char name[64];
  int ok = parse_record_header_name(&app, "Record Point", name, sizeof(name));
  TEST_ASSERT_EQUAL_INT(1, ok);
  TEST_ASSERT_EQUAL_STRING("Point", name);
}

/**
 * @brief Vérifie l'extraction du nom de type depuis Type ... est enregistrement
 */
static void test_parse_record_header_name_type(void)
{
  char name[64];
  int ok = parse_record_header_name(&app, "Type Point est enregistrement", name, sizeof(name));
  TEST_ASSERT_EQUAL_INT(1, ok);
  TEST_ASSERT_EQUAL_STRING("Point", name);
}

/**
 * @brief Vérifie le parsing d'un champ d'enregistrement
 */
static void test_parse_record_field(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(1, app.nrecord_types);
  TEST_ASSERT_EQUAL_INT(1, app.record_types[0].nfields);
  TEST_ASSERT_EQUAL_STRING("x", app.record_types[0].fields[0].name);
  TEST_ASSERT_EQUAL_INT(V_INT, app.record_types[0].fields[0].type);
}

/**
 * @brief Vérifie le parsing de plusieurs champs
 */
static void test_parse_record_multiple_fields(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(2, app.record_types[0].nfields);
  TEST_ASSERT_EQUAL_STRING("x", app.record_types[0].fields[0].name);
  TEST_ASSERT_EQUAL_STRING("y", app.record_types[0].fields[1].name);
}

/**
 * @brief Vérifie qu'un champ malformé est compté au parsing
 */
static void test_parse_malformed_record_field_counted(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nfoo bar\n"
                    "FinEnregistrement\nBegin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "malformed record field") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'un champ non scalaire est compté
 */
static void test_parse_record_field_must_be_scalar_counted(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nEnregistrement Boite\nVariable p : Point\n"
                    "FinEnregistrement\nBegin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "must have a scalar type") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'un champ en double est compté
 */
static void test_parse_duplicate_record_field_counted(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable x : reel\nFinEnregistrement\nBegin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "duplicate record field") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'une définition non fermée est comptée
 */
static void test_parse_unclosed_record_definition_counted(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Begin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int last_idx = app.nerror_stored - 1;
  int found = strstr(app_stored_error_message(&app, last_idx), "unclosed record") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'un type défini deux fois est compté
 */
static void test_parse_duplicate_record_type_counted(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nEnregistrement Point\nVariable y : entier\n"
                    "FinEnregistrement\nBegin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "duplicate record type") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie que trop de champs sont comptés
 */
static void test_parse_too_many_record_fields_counted(void)
{
  static char src[2048];
  int offset = snprintf(src, sizeof(src), "Algorithm Test\nEnregistrement R\n");
  for (int field_idx = 0; field_idx < 17; field_idx++)
  {
    snprintf(src + offset, sizeof(src) - (size_t) offset, "Variable c%d : entier\n", field_idx);
    offset += (int) strlen(src + offset);
  }
  snprintf(src + offset, sizeof(src) - (size_t) offset,
           "FinEnregistrement\nBegin\nAfficher 42\nEnd\n");

  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too many record fields") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_INT(MAX_RECORD_FIELDS, app.record_types[0].nfields);
}

/**
 * @brief Vérifie que trop de types sont comptés
 */
static void test_parse_too_many_record_types_counted(void)
{
  static char src[8192];
  int offset = snprintf(src, sizeof(src), "Algorithm Test\n");
  for (int record_idx = 0; record_idx < 33; record_idx++)
  {
    snprintf(src + offset, sizeof(src) - (size_t) offset,
             "Enregistrement R%d\nVariable x : entier\nFinEnregistrement\n", record_idx);
    offset += (int) strlen(src + offset);
  }
  snprintf(src + offset, sizeof(src) - (size_t) offset, "Begin\nAfficher 42\nEnd\n");

  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too many record types") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_INT(MAX_RECORD_TYPES, app.nrecord_types);
}

/**
 * @brief Vérifie le parsing complet d'un programme avec enregistrement
 */
static void test_parse_routine_and_record_registration(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\n"
                    "Fonction carre(a : entier) : entier\nRetourner a * a\nFinFonction\n"
                    "Procedure affiche(p : Point)\nAfficher p.x\nFinProcedure\n"
                    "Variable p : Point\nBegin\nAfficher p.x\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(1, app.nrecord_types);
  TEST_ASSERT_EQUAL_INT(2, app.record_types[0].nfields);
  TEST_ASSERT_EQUAL_STRING("x", app.record_types[0].fields[0].name);
  TEST_ASSERT_EQUAL_STRING("y", app.record_types[0].fields[1].name);
  TEST_ASSERT_EQUAL_INT(2, app.nroutines);
  TEST_ASSERT_EQUAL_STRING("carre", app.routines[0].name);
  TEST_ASSERT_EQUAL_INT(1, app.routines[0].is_function);
  TEST_ASSERT_EQUAL_INT(1, app.routines[0].nparams);
  TEST_ASSERT_EQUAL_STRING("a", app.routines[0].params[0].name);
  TEST_ASSERT_GREATER_THAN(app.routines[0].body_start, app.routines[0].body_end);
  TEST_ASSERT_EQUAL_STRING("affiche", app.routines[1].name);
  TEST_ASSERT_EQUAL_INT(0, app.routines[1].is_function);
  TEST_ASSERT_EQUAL_INT(0, app.routines[1].params[0].record_type);
}

/**
 * @brief Vérifie les fermants orphelins enregistrement
 */
static void test_parse_orphan_record_end_counted(void)
{
  const char* src = "Algorithm Test\nBegin\nFinEnregistrement\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "record closing") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

TEST_GROUP(parser_records_tests);

TEST_SETUP(parser_records_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(parser_records_tests)
{
}

TEST(parser_records_tests, test_parse_record_header_name_enregistrement)
{
  test_parse_record_header_name_enregistrement();
}

TEST(parser_records_tests, test_parse_record_header_name_record)
{
  test_parse_record_header_name_record();
}

TEST(parser_records_tests, test_parse_record_header_name_type)
{
  test_parse_record_header_name_type();
}

TEST(parser_records_tests, test_parse_record_field)
{
  test_parse_record_field();
}

TEST(parser_records_tests, test_parse_record_multiple_fields)
{
  test_parse_record_multiple_fields();
}

TEST(parser_records_tests, test_parse_malformed_record_field_counted)
{
  test_parse_malformed_record_field_counted();
}

TEST(parser_records_tests, test_parse_record_field_must_be_scalar_counted)
{
  test_parse_record_field_must_be_scalar_counted();
}

TEST(parser_records_tests, test_parse_duplicate_record_field_counted)
{
  test_parse_duplicate_record_field_counted();
}

TEST(parser_records_tests, test_parse_unclosed_record_definition_counted)
{
  test_parse_unclosed_record_definition_counted();
}

TEST(parser_records_tests, test_parse_duplicate_record_type_counted)
{
  test_parse_duplicate_record_type_counted();
}

TEST(parser_records_tests, test_parse_too_many_record_fields_counted)
{
  test_parse_too_many_record_fields_counted();
}

TEST(parser_records_tests, test_parse_too_many_record_types_counted)
{
  test_parse_too_many_record_types_counted();
}

TEST(parser_records_tests, test_parse_routine_and_record_registration)
{
  test_parse_routine_and_record_registration();
}

TEST(parser_records_tests, test_parse_orphan_record_end_counted)
{
  test_parse_orphan_record_end_counted();
}

TEST_GROUP_RUNNER(parser_records_tests)
{
  RUN_TEST_CASE(parser_records_tests, test_parse_record_header_name_enregistrement);
  RUN_TEST_CASE(parser_records_tests, test_parse_record_header_name_record);
  RUN_TEST_CASE(parser_records_tests, test_parse_record_header_name_type);
  RUN_TEST_CASE(parser_records_tests, test_parse_record_field);
  RUN_TEST_CASE(parser_records_tests, test_parse_record_multiple_fields);
  RUN_TEST_CASE(parser_records_tests, test_parse_malformed_record_field_counted);
  RUN_TEST_CASE(parser_records_tests, test_parse_record_field_must_be_scalar_counted);
  RUN_TEST_CASE(parser_records_tests, test_parse_duplicate_record_field_counted);
  RUN_TEST_CASE(parser_records_tests, test_parse_unclosed_record_definition_counted);
  RUN_TEST_CASE(parser_records_tests, test_parse_duplicate_record_type_counted);
  RUN_TEST_CASE(parser_records_tests, test_parse_too_many_record_fields_counted);
  RUN_TEST_CASE(parser_records_tests, test_parse_too_many_record_types_counted);
  RUN_TEST_CASE(parser_records_tests, test_parse_routine_and_record_registration);
  RUN_TEST_CASE(parser_records_tests, test_parse_orphan_record_end_counted);
}
