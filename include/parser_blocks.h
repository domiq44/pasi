/**
 * @file parser_blocks.h
 * @brief Matching et validation des blocs de contrôle
 * @details Pile typée pour Si/Sinon/FinSi, TantQue/FinTantQue, Pour/FinPour,
 * Repeter/Jusqu'a. Détection des blocs orphelins, croisés, non fermés.
 */
#ifndef PARSER_BLOCKS_H
#define PARSER_BLOCKS_H

#include "app.h"

/* Effectue le matching des blocs après que tous les statements sont classifiés
 * et que les routines/enregistrements sont résolus. Remplit les champs jump/
 * jump_false/repeat_idx, comptabilise les erreurs. */
void match_blocks(App* app);

/* Vérifie la présence du Fin/End final (dernier statement non-commentaire). */
void check_final_fin(App* app);

#endif /* PARSER_BLOCKS_H */
