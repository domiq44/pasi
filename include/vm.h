#ifndef VM_H
#define VM_H

#include "app.h"
#include "vm_vars.h"
#include "vm_routines.h"
#include "vm_io.h"
#include "vm_errors.h"
#include "vm_call.h"

/* Réinitialise l'état d'exécution (variables, frames, pc, résultats, etc.). */
void reset_exec(App* app);

/* Exécute une seule instruction au pc courant. Retourne 1 si une instruction
 * a été exécutée, 0 si terminé (pc invalide, running=0, step_gate refuse,
 * limite de pas atteinte). */
int step_one(App* app);

#endif
