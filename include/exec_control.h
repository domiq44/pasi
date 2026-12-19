/**
 * @file exec_control.h
 * @brief Contrôleur du thread d'exécution interactive (pas à pas)
 * @details Un thread worker exécute step_one() pas à pas ; le hook
 * App.step_gate le gare devant chaque instruction — y compris celles
 * des corps de routines, via la boucle imbriquée de vm_execute_call.
 * Le thread appelant (UI) ne doit lire App que worker garé ou terminé.
 * La saisie Lire est déléguée au thread appelant par hand-off
 * (need_input) : le worker ne touche jamais le terminal.
 * Aucune dépendance ncurses : testable sans terminal.
 */
#ifndef EXEC_CONTROL_H
#define EXEC_CONTROL_H

#include "app.h"
#include <stddef.h>

typedef struct ExecControl ExecControl;

/* Crée le contrôleur (non démarré) pour un App donné. NULL si alloc échoue. */
ExecControl* exec_control_create(App* app);
/* Arrête le worker si besoin puis libère le contrôleur (NULL toléré). */
void exec_control_destroy(ExecControl* ctl);
/* Installe les hooks (step_gate/read_line) et démarre le worker si besoin. */
void exec_control_start(ExecControl* ctl);
/* Arrêt propre : réveille le worker, l'avorte au prochain gate, joint. */
void exec_control_stop(ExecControl* ctl);
/* Attend worker garé ou terminé ; 1 si cet état est atteint avant délai. */
int exec_control_wait_parked(ExecControl* ctl, int timeout_ms);
/* Séquence de l'arrêt courant (incrémentée à chaque park du worker). */
int exec_control_park_seq(ExecControl* ctl);
/* Attend le prochain arrêt après seen_seq (ou la fin du worker) ;
 * rend la nouvelle séquence, séquence courante si terminé, -1 si délai. */
int exec_control_wait_parked_since(ExecControl* ctl, int seen_seq, int timeout_ms);
int exec_control_is_parked(ExecControl* ctl);
int exec_control_is_done(ExecControl* ctl);
/* Autorise une instruction supplémentaire ; discard annule les jetons. */
void exec_control_grant_step(ExecControl* ctl);
void exec_control_discard_tokens(ExecControl* ctl);
/* Saisie Lire en attente ? Si oui, copie le nom de variable et rend 1. */
int exec_control_take_input_request(ExecControl* ctl, char* name_out, size_t name_size);
/* Fournit la ligne saisie sur le thread appelant (input_ok=0 simule un EOF). */
void exec_control_provide_input(ExecControl* ctl, const char* text, int input_ok);

#endif
