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

/**
 * @brief Contrôleur du thread worker d'exécution (type incomplet, défini dans src/exec_control.c).
 */
typedef struct ExecControl ExecControl;

/**
 * @brief Crée le contrôleur (non démarré) pour un App donné.
 * @param app[in] contexte d'exécution (non NULL).
 * @return nouveau contrôleur, ou NULL si l'allocation échoue.
 */
ExecControl* exec_control_create(App* app);

/**
 * @brief Arrête le worker si besoin puis libère le contrôleur.
 * @param ctl[in,out] contrôleur à détruire (NULL toléré).
 */
void exec_control_destroy(ExecControl* ctl);

/**
 * @brief Installe les hooks (step_gate/read_line) et démarre le worker si besoin.
 * @param ctl[in,out] contrôleur (non NULL).
 * @details Le worker commence à exécuter step_one() et se gare devant chaque
 *         instruction jusqu'à ce qu'un jeton soit accordé.
 */
void exec_control_start(ExecControl* ctl);

/**
 * @brief Arrêt propre : réveille le worker, l'avorte au prochain gate, joint.
 * @param ctl[in,out] contrôleur (non NULL).
 */
void exec_control_stop(ExecControl* ctl);

/**
 * @brief Attend que le worker soit garé ou terminé.
 * @param ctl[in,out] contrôleur (non NULL).
 * @param timeout_ms[in] délai maximum en millisecondes.
 * @return 1 si l'état garé/terminé est atteint avant le délai, 0 sinon.
 */
int exec_control_wait_parked(ExecControl* ctl, int timeout_ms);

/**
 * @brief Séquence de l'arrêt courant (incrémentée à chaque park du worker).
 * @param ctl[in,out] contrôleur (non NULL).
 * @return numéro de séquence du dernier park.
 */
int exec_control_park_seq(ExecControl* ctl);

/**
 * @brief Attend le prochain arrêt après seen_seq (ou la fin du worker).
 * @param ctl[in,out] contrôleur (non NULL).
 * @param seen_seq[in] séquence déjà observée.
 * @param timeout_ms[in] délai maximum en millisecondes.
 * @return nouvelle séquence, séquence courante si terminé, -1 si délai dépassé.
 */
int exec_control_wait_parked_since(ExecControl* ctl, int seen_seq, int timeout_ms);

/**
 * @brief Indique si le worker est actuellement garé.
 * @param ctl[in] contrôleur (non NULL).
 * @return 1 si garé, 0 sinon.
 */
int exec_control_is_parked(ExecControl* ctl);

/**
 * @brief Indique si le worker a terminé.
 * @param ctl[in] contrôleur (non NULL).
 * @return 1 si terminé, 0 sinon.
 */
int exec_control_is_done(ExecControl* ctl);

/**
 * @brief Autorise une instruction supplémentaire.
 * @param ctl[in,out] contrôleur (non NULL).
 * @details Le gate step_gate retourne 1 pour une instruction, puis retourne
 *         0 jusqu'au prochain grant_step.
 */
void exec_control_grant_step(ExecControl* ctl);

/**
 * @brief Annule les jetons de step en attente.
 * @param ctl[in,out] contrôleur (non NULL).
 */
void exec_control_discard_tokens(ExecControl* ctl);

/**
 * @brief Vérifie si une saisie Lire est en attente.
 * @param ctl[in,out] contrôleur (non NULL).
 * @param name_out[out] tampon pour le nom de la variable (non NULL).
 * @param name_size[in] taille du tampon name_out.
 * @return 1 si une saisie est en attente (nom copié dans name_out), 0 sinon.
 */
int exec_control_take_input_request(ExecControl* ctl, char* name_out, size_t name_size);

/**
 * @brief Fournit la ligne saisie sur le thread appelant.
 * @param ctl[in,out] contrôleur (non NULL).
 * @param text[in] ligne saisie (non NULL, peut être vide pour EOF simulé).
 * @param input_ok[in] 1 si la saisie est valide, 0 simule un EOF.
 * @details Appelé par le thread UI après avoir demandé la saisie à l'utilisateur.
 */
void exec_control_provide_input(ExecControl* ctl, const char* text, int input_ok);

#endif
