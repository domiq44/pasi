#ifndef VM_H
#define VM_H

#include "app.h"
#include "vm_vars.h"
#include "vm_routines.h"
#include "vm_io.h"
#include "vm_errors.h"
#include "vm_call.h"

/**
 * @file vm.h
 * @brief Cœur d'exécution de la machine virtuelle
 * @details Définit reset_exec() et step_one() : le dispatcher d'instructions
 * qui exécute une étape du programme pseudo-code. Le thread UI n'exécute jamais
 * step_one() directement (le hand-off se fait via exec_control).
 */

/**
 * @brief Réinitialise l'état d'exécution entre deux exécutions (ou replays).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @details Remet à zéro : nframes, pc, running, steps, résultats, flags
 *         initialized des instructions, et libère la valeur de retour d'enregistrement.
 *         Les hooks read_line et step_gate sont préservés. Ne touche pas aux
 *         variables globales ni aux définitions de routines/enregistrements.
 */
void reset_exec(App* app);

/**
 * @brief Exécute une seule instruction au pc courant.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @return 1 si une instruction a été exécutée, 0 si l'exécution est terminée
 *         (pc invalide, running=0, step_gate refuse, ou limite de pas atteinte).
 * @details Incrémente app->steps, vérifie le budget max_steps, invoque le hook
 *         step_gate s'il est défini, puis dispatche selon le type d'instruction
 *         (assignation, condition, boucle, E/S, appel de routine, etc.).
 */
int step_one(App* app);

#endif
