/**
 * @file utils.h
 * @brief Utilitaires de manipulation de chaînes sécurisés
 * @details Fournit safe_strcpy et safe_strcat qui garantissent le
 * terminateur null et ne débordent jamais le tampon de destination.
 */
#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

/**
 * @brief Copie sécurisée d'une chaîne
 * @details Copie src dans dst en s'assurant que dst est toujours
 * null-terminé et que l'écriture ne dépasse pas dstsize octets.
 * @return 1 si une troncation a eu lieu, 0 sinon.
 */
int safe_strcpy(char* dst, const char* src, size_t dstsize);

/**
 * @brief Concaténation sécurisée d'une chaîne
 * @details Ajoute src à la fin de dst en s'assurant que dst est toujours
 * null-terminé et que l'écriture ne dépasse pas dstsize octets.
 * @return 1 si une troncation a eu lieu, 0 sinon.
 */
int safe_strcat(char* dst, const char* src, size_t dstsize);

#endif
