/**
 * @file fuzz_parser.c
 * @brief Harnais de fuzzing pour le parseur et la VM du pseudo-code
 * @details Point d'entrée libFuzzer (make fuzz) : chaque entrée est
 * interprétée comme un programme pseudo-code complet (parsing VM incluse,
 * mode batch borné) afin de traquer crashs, débordements et boucles
 * non bornées sur des entrées adverses. Un mode autonome (-DFUZZ_STANDALONE)
 * lit stdin et joue une seule entrée.
 */
#include "../include/app.h"
#include "../include/parser.h"
#include "../include/vm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Joue une entrée de fuzzing comme un programme pseudo-code complet
 * @details Copie l'entrée en chaîne C, réinitialise l'application avec un
 * budget d'étapes borné en mode batch, puis parse et exécute jusqu'à
 * terminaison (budget ou EOF de Lire inclus). L'App est alloué localement
 * (pas de state global) pour permettre le fuzzing parallèle.
 */
int LLVMFuzzerTestOneInput(const unsigned char* data, size_t size)
{
  App fuzz_app;
  char* src = malloc(size + 1);
  if (!src)
  {
    return 0;
  }
  memcpy(src, data, size);
  src[size] = '\0';
  app_init(&fuzz_app);
  fuzz_app.max_steps = 100000;
  fuzz_app.batch = 1;
  parse_program(&fuzz_app, src);
  reset_exec(&fuzz_app);
  while (fuzz_app.running)
  {
    step_one(&fuzz_app);
  }
  app_destroy(&fuzz_app);
  free(src);
  return 0;
}

#ifdef FUZZ_STANDALONE
/**
 * @brief Mode autonome : joue le contenu complet de stdin une seule fois
 * @details Utile pour reproduire un crash trouvé par libFuzzer sans
 * reconstruire avec le moteur de fuzzing
 */
int main(void)
{
  static char buffer[1 << 20];
  size_t total = fread(buffer, 1, sizeof(buffer) - 1, stdin);
  buffer[total] = '\0';
  return LLVMFuzzerTestOneInput((const unsigned char*) buffer, total);
}
#endif
