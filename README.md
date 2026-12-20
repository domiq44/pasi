# pasi

**pasi** = **P**seudo-code **A**s **S**cript **I**nterpreter — un interpréteur de pseudo-code algorithmique (sous-ensemble de type scolaire/université) écrit en C11.

Il propose deux modes d'exécution :

- **Interface ncurses interactive** : pas à pas, points d'arrêt, coloration syntaxique française et anglaise, panneaux Code / Variables / Résultats
- **Mode batch** : exécution sans interface, sorties sur stdout, saisie sur stdin, code de sortie reflétant les erreurs — idéal pour les pipelines CI

![Interface ncurses interactive](docs/README_SCREEN.png)

Couvert par des tests unitaires et d'intégration.

## Démarrage rapide

```bash
# Compilation (binaire interactif avec ncurses)
make

# Exécution interactive sur un exemple
./build/pasi data/04_table_multiplication_paires_pour.txt

# Exécution batch (sans interface, sortie sur stdout)
./build/pasi --batch data/04_table_multiplication_paires_pour.txt

# Tests unitaires et d'intégration
make test
make test-integration
```

## Documentation détaillée

| Document | Contenu |
| --- | --- |
| [docs/INSTALL.md](docs/INSTALL.md) | Prérequis, compilation, variantes de build |
| [docs/USAGE.md](docs/USAGE.md) | Utilisation : CLI, mode interactif, mode batch |
| [docs/LANGUAGE.md](docs/LANGUAGE.md) | Référence du langage pseudo-code (syntaxe, types, structures) |
| [docs/UI.md](docs/UI.md) | Interface ncurses : panneaux, raccourcis, configuration |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Architecture interne : modules, contrats, threads |
| [docs/TESTING.md](docs/TESTING.md) | Tests unitaires, intégration, couverture, CI, fuzzing |
| [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md) | Conventions de code, qualité, processus de contribution |
| [docs/SCRIPTS.md](docs/SCRIPTS.md) | Scripts d'aide dans `tools/` |
| [docs/USER_GUIDE.md](docs/USER_GUIDE.md) | Guide utilisateur : fonctionnement, installation, utilisation au quotidien |
| [docs/DEVELOPER_GUIDE.md](docs/DEVELOPER_GUIDE.md) | Guide développeur : architecture, structure, conventions pour les contributeurs |
| [data/README.md](data/README.md) | Catalogue des 60 exemples exécutables |

## Licence

Projet pédagogique, distribué sous licence MIT (voir [LICENSE](LICENSE)).
