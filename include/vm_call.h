/**
 * @file vm_call.h
 * @brief Types et fonctions pour l'exécution d'appels de routines
 * @details Définition de CallArg et déclarations pour parse/évaluation
 * d'arguments d'appel, exécution de routines, et gestion frames.
 */
#ifndef VM_CALL_H
#define VM_CALL_H

#include "app.h"

/* One evaluated call argument: either a scalar value or a copied record
 * (rec_elems owned by the caller, released by vm_free_call_args). */
typedef struct
{
  int is_record;
  Value scalar;
  Value* rec_elems;
  int rec_len;
  int rec_type;
} CallArg;

/* Drops the innermost call frame: its slots (params + locals) are freed
 * and nvars returns to the frame base, leaving globals untouched. */
void pop_frame(App* app);

/* Pops the current frame and resumes the caller statement. */
void finish_frame_return(App* app);

/* Empties the record return value (heap). */
void clear_record_retval(App* app);

/* Default return register for a fallthrough (no Retourner): zero in the
 * declared return type, zeroed fields for a record return. */
void set_default_retval(App* app, const Routine* routine);

/* Lossless scalar conversions accepted by assign_to_value, factored out
 * so call validation can check arguments before pushing a frame. */
int scalar_type_compatible(VType declared, Value val);

/* Parses "name(arg, ...)" from text: extracts the routine name and
 * evaluates each top-level argument (strings and nested ()/[] aware).
 * Returns 0 (with the copies made so far in args, nargs set) when the
 * parenthesised list is malformed or overflows MAX_ROUTINE_PARAMS. */
int parse_call_args(App* app, const char* text, char* name_out, size_t name_size, CallArg* args,
                    int* nargs_out,  // NOLINT(bugprone-easily-swappable-parameters)
                    int* whole_out); // NOLINT(bugprone-easily-swappable-parameters)

/* Frees the heap copies made by parse_call_args/eval_call_arg_string. */
void vm_free_call_args(CallArg* args, int nargs);

/* Public entry point to execute a routine call (from ST_CALL or a function
 * expression). Validates args, pushes frame, runs body via step_one() loop,
 * pops frames, restores pc. Returns 1 on success, 0 on counted call error. */
int vm_execute_call(App* app, const char* name, CallArg* args, int nargs);

#endif /* VM_CALL_H */
