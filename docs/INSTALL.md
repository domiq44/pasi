# Installation et compilation

## Prérequis

- `gcc` ou `clang`
- `libncurses-dev` (ou `ncurses-devel`) — uniquement pour le build interactif complet
- `make`

Le binaire batch (`build/pasi-batch`) ne dépend pas de ncurses.

## Compilation

```bash
# Binaire principal (interface ncurses interactive)
make

# Binaire batch autonome, sans UI ni lien ncurses (branche -DALGO_NO_UI)
make build/pasi-batch

# Nettoyage des artefacts de build
make clean
```

Le binaire principal est généré dans `build/pasi`. Les objets et binaires sont
dans `build/`. `build/pasi-batch` rejoue exactement le même mode `--batch`
(sans `--batch`, il refuse explicitement : l'interface n'existe pas dans ce
build) ; les objets correspondants vivent dans `build/obj-batch/`.

## Variantes de build

Le `Makefile` supporte plusieurs variantes (objets isolés dans `build/`) :

| Variante | Répertoire objets | Drapeaux | Usage |
| --- | --- | --- | --- |
| normale | `build/obj/` | `-Wall -Wextra -std=c11` | Build principal |
| san | `build/obj-san/` | `+ -fsanitize=address,undefined -g` | ASan + UBSan |
| tsan | `build/obj-tsan/` | `+ -fsanitize=thread -g` | ThreadSanitizer |
| cov | `build/obj-cov/` | `+ -fprofile-arcs -ftest-coverage` | Couverture gcov |
| batch | `build/obj-batch/` | `+ -DALGO_NO_UI` | Binaire sans ncurses |

Les dépendances d'en-têtes sont générées par `-MMD` ; `make -j` fonctionne.
