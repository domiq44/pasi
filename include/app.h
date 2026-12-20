#ifndef APP_H
#define APP_H
#include "log.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Constants as enum per modernize-macro-to-enum */
enum
{
  MAX_LINES = 2000,
  MAX_VARS = 256,
  MAX_STMTS = 2000,
  MAX_STR = 512,
  MAX_FILE_SIZE = 1048576,
  /* Default execution-step budget (fuel): bounds runaway loops in batch
   * and auto-run modes. --max-steps 0 disables the budget. */
  DEFAULT_MAX_STEPS = 1000000,
  /* Diagnostics ring: only the last MAX_STORED_ERRORS counted errors are
   * kept (message + source line) for batch stderr and the UI status bar. */
  MAX_STORED_ERRORS = 64,
  MAX_ERROR_MSG = 256,
  /* Maximum number of array dimensions supported (1D or 2D). */
  MAX_DIMS = 2,
  /* Maximum number of elements in a declared array (heap-allocated per
   * variable, see Var.elems). Per-dimension limit: 1..MAX_ARRAY_LEN each,
   * product must not exceed MAX_ARRAY_LEN * MAX_ARRAY_LEN. */
  MAX_ARRAY_LEN = 1024,
  MAX_ROUTINES = 64,
  MAX_ROUTINE_PARAMS = 16,
  MAX_CALL_DEPTH = 64,
  MAX_RECORD_TYPES = 32,
  MAX_RECORD_FIELDS = 16,
};

typedef enum
{
  V_INT,
  V_DOUBLE,
  V_STR,
  V_BOOL,
} VType;

typedef struct
{
  VType type;
  /* Active member matches `type`; other members must not be read. */
  union
  {
    int i;
    double d;
    char s[MAX_STR];
    int b;
  };
} Value;

typedef struct
{
  char name[64];
  VType type;
  Value val;
  int defined;
  /* Array storage owned by the App: NULL/0 for scalar variables; for an
   * array variable, elems holds array_dims[0] * (array_dims[1] > 0 ?
   * array_dims[1] : 1) elements of `type` each, laid out row-major.
   * array_dims[0] == 0 means scalar; array_dims[1] == 0 means 1D.
   * Released by app_release_arrays() (parse_program, reset_exec). */
  Value* elems;
  int array_dims[MAX_DIMS];
  /* Record storage: record_type >= 0 indexes App.record_types and elems
   * then holds record_len field values (scalar fields only); -1 for
   * scalar/array variables. Released like array storage. */
  int record_type;
  int record_len;
} Var;

/* One scalar field of a record type declared in the program. */
typedef struct
{
  char name[64];
  VType type;
} RecordField;

typedef struct
{
  char name[64];
  int nfields;
  RecordField fields[MAX_RECORD_FIELDS];
} RecordType;

/* One typed parameter of a routine definition. record_type is resolved
 * after parsing (record types may be declared later in the file);
 * type_name keeps the declared spelling meanwhile. */
typedef struct
{
  char name[64];
  VType type;
  int record_type;
  char type_name[64];
} RoutineParam;

/* A Fonction/Procedure definition registered by the parser. The body is
 * the statement range (body_start, body_end) in App.stmts; main flow
 * jumps over it via the header statement's jump, calls execute it. */
typedef struct
{
  char name[64];
  int is_function;
  VType ret_type;
  int ret_record;
  char ret_type_name[64];
  int nparams;
  RoutineParam params[MAX_ROUTINE_PARAMS];
  int body_start;
  int body_end;
} Routine;

typedef enum
{
  ST_ASSIGN,
  ST_IF,
  ST_ELSE,
  ST_ENDIF,
  ST_WHILE,
  ST_ENDWHILE,
  ST_FOR,
  ST_ENDFOR,
  ST_REPEAT,
  ST_UNTIL,
  ST_PRINT,
  ST_INPUT,
  ST_DECL,
  ST_NOP,
  ST_UNSUPPORTED,
  ST_ROUTINE_DEF,
  ST_ROUTINE_END,
  ST_RECORD_DEF,
  ST_RECORD_END,
  ST_RETURN,
  ST_CALL,
} StmtType;

typedef struct
{
  StmtType type;
  char raw[512];
  int src_line; /* 1-based physical source line, 0 when unset */
  int jump;
  int jump_false;
  int initialized;
  char var[64];
  char expr[512];
  char cond[512];
  char start[128], end[128];
  int step;
  char step_expr[128];
  int repeat_idx;
  char vtype[32];
  /* ST_DECL pre-parse au parsing (parser_decl.c) : segment des noms apres
   * le mot-cle Variable, type elementaire resolu syntaxiquement (sans le
   * prefixe tableau[N] d'/de/of), taille tableau du type (0 = scalaire,
   * >0 = taille, -1 = invalide) et presence du ':' avant le type. La
   * resolution semantique du type et la creation des variables restent
   * a l'execution (exec_decl_stmt, vm_vars.c). */
  char decl_names[512];
  char decl_type[64];
  int decl_type_array_len;
  int decl_type_array_len2; /* Second dimension for 2D arrays (0 = 1D). */
  int decl_has_colon;
} Stmt;

typedef struct
{
  Stmt stmts[MAX_STMTS];
  int nstmts;
  Var vars[MAX_VARS];
  int nvars;
  /* Record types and routines registered by parse_program. Call frames
   * stack variable slots above the globals: frame_bases[k] is the first
   * slot index of call depth k (locals+params), globals live below
   * frame_bases[0]; find_var searches the current frame, then globals. */
  RecordType record_types[MAX_RECORD_TYPES];
  int nrecord_types;
  Routine routines[MAX_ROUTINES];
  int nroutines;
  int frame_bases[MAX_CALL_DEPTH];
  int call_return_pcs[MAX_CALL_DEPTH];
  int call_routine_stack[MAX_CALL_DEPTH];
  int nframes;
  /* Return registers set by Retourner/fallthrough, read by the caller:
   * func_retval for scalar functions, record_retval (heap copy of the
   * field values) for record-returning ones. */
  Value func_retval;
  Value* record_retval;
  int record_retval_len;
  int record_retval_type;
  char results[4096];
  int results_truncated;
  /* Streaming batch output: when non-NULL, each Afficher line is written
   * there immediately and results[] stays unused (no size limit). NULL in
   * interactive mode and unit tests, where lines accumulate in results[].
   * Owned by the caller (run_batch sets it to stdout), never by App. */
  FILE* output_fp;
  int pc;
  int running;
  /* Logger injecte : lie par logger_bind_app() a l'entree de parse_program,
   * step_one et eval_expr ; les erreurs y sont enregistrees (anneau) et
   *ecrites sur logger.file (repli fichier global). */
  Logger logger;
  /* Injection de la saisie Lire : fonction fournie par la couche UI
   * (echo/mvprintw/getnstr), NULL = lecture stdin (batch/tests). Retourne
   * 1 si une ligne a ete lue dans buf, 0 sur EOF. Conservee par
   * reset_exec/parse_program, comme output_fp. */
  int (*read_line)(void* ctx, const char* var_name, char* buf, int buf_size);
  void* read_ctx;
  /* Optional execution gate hook called at the entry of every step_one()
   * (top level and nested callee steps alike): returning 0 aborts the
   * execution. The interactive UI installs it to pause between any two
   * statements, including inside routine bodies; NULL in batch/tests.
   * Preserved by reset_exec/parse_program, like read_ctx. */
  int (*step_gate)(void* ctx);
  void* step_gate_ctx;
  char code_lines[MAX_LINES][512];
  int ncode;
  int error_count;
  /* Ring of the last MAX_STORED_ERRORS counted errors: error_next is the
   * next slot to overwrite, nerror_stored saturates at MAX_STORED_ERRORS.
   * Filled by log_error_at(&logger, ...) (parse_program, step_one and
   * eval_expr bind the logger first); cleared by parse_program only, so
   * parse diagnostics survive reset_exec like error_count does. */
  char error_messages[MAX_STORED_ERRORS][MAX_ERROR_MSG];
  int error_lines[MAX_STORED_ERRORS];
  int nerror_stored;
  int error_next;
  int current_src_line;
  long steps;
  long max_steps;
  int strict_vars;
  int batch;
  /* Chemin du fichier charge, affiche dans la barre de statut. Vide si aucun. */
  char source_file[512];
} App;

/* Version de l'application (affichee par --version, dans l'aide CLI et
 * dans l'ecran d'aide de l'UI). */
#define PASI_VERSION "1.0.0"

/**
 * @brief Initialise un contexte App fraîchement alloué.
 * @param app[in,out] contexte d'exécution (non NULL, déjà alloué).
 * @details Met toute la structure à zéro, active l'exécution (running = 1)
 * et définit le budget de pas par défaut (DEFAULT_MAX_STEPS).
 */
void app_init(App* app);

/**
 * @brief Détruit un contexte App et libère ses ressources heap.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @details Libère les tableaux et enregistrements (app_release_arrays) ainsi
 *         que la valeur de retour d'enregistrement (clear_record_retval).
 */
void app_destroy(App* app);

#endif