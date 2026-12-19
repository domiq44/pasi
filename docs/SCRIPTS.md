# Scripts d'aide (`tools/`)

Le répertoire `tools/` contient des scripts d'aide POSIX `sh` (rendus
exécutables) pour les opérations de développement courantes. Ils ne font pas
partie de la construction ni des tests CI ; ce sont des facilitateurs pour le
développeur local.

| Script | Rôle |
| --- | --- |
| `tools/coverage_report.sh [dir]` | Génère un rapport texte lisible à partir des JSON gcov produits par `make coverage` (taux par module, total, seuils du gate). Défaut : `build/obj-cov`. |
| `tools/fuzz_replay.sh [entrée]` | Rejoue une entrée corpus fuzz (fichier ou répertoire) contre le harnais `build/fuzz_parser`. Sans argument, rejoue `data/` puis `build/fuzz_corpus/` s'ils existent. |
| `tools/quality_check.sh` | Enchaîne build, format, format-check, lint, cppcheck, tests unitaires (headless), intégration batch, sanitize et couverture. Retourne 0 si tout est vert, non-nul sinon. |

## Exemples

### Rapport de couverture

```bash
./tools/coverage_report.sh build/obj-cov
```

### Rejouer une entrée fuzz

```bash
# Rejouer un fichier d'entrée spécifique
./tools/fuzz_replay.sh build/fuzz_corpus/crash-xxxxxxxx

# Rejouer tout un répertoire
./tools/fuzz_replay.sh build/fuzz_corpus/

# Sans argument : rejoue data/ puis build/fuzz_corpus/ s'ils existent
./tools/fuzz_replay.sh
```

### Vérification qualité complète

```bash
./tools/quality_check.sh
```

Enchaîne : build, format, format-check (`git diff --exit-code`), lint,
cppcheck, tests unitaires (headless), intégration batch, sanitize et
couverture. Retourne 0 si tout est vert.
