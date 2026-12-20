# Contribution

## Conventions de code

### Cartouche de fichier

Chaque fichier de code (production et test) doit commencer par un cartouche :

```c
/**
 * @file test_expr.c
 * @brief Tests unitaires pour le module d'évaluation d'expressions (expr.c)
 * @details Couvre les littéraux, opérateurs arithmétiques, comparaisons, logique, concaténation
 */
```

### Commentaire de fonction de test

Chaque fonction de test unitaire doit commencer par un commentaire :

```c
/**
 * @brief Vérifie l'évaluation d'un littéral entier
 * @details Teste que "42" retourne un Value de type V_INT avec valeur 42
 */
```

### Accolades obligatoires

Toutes les structures de contrôle (`if`, `else if`, `else`, `for`, `while`,
`do-while`) doivent utiliser des accolades `{}`, même pour une seule
instruction.

### Formatage

Style LLVM, 2 espaces, 100 colonnes, accolades Allman. Appliqué par
`clang-format -i` via `make format`.

### Structure des tests

- 1 fonction par scénario de test
- Pattern AAA (Given / When / Then)
- Un fichier de test par module (`test_<module>.c`)

## Qualité

```bash
make format
make lint
make cppcheck
make quality   # format + lint + cppcheck + sanitize
```

La CI exécute `make format && git diff --exit-code` (bloquant si le code
n'est pas déjà formaté). Le lint est bloquant (`WarningsAsErrors: '*'` dans
`.clang-tidy`).

## Processus

1. Créer une branche à partir de `main`
2. Implémenter la fonctionnalité avec ses tests unitaires
3. Vérifier : `make quality`, `make test`, `make test-integration`, `make coverage`
4. Ouvrir une pull request vers `main`
5. La CI valide automatiquement : build, tests, intégration, UI smoke, format,
   lint, cppcheck, sanitize, couverture, markdownlint

## Documentation

Toute documentation du projet doit être au format Markdown et passer
`markdownlint` sans erreur avant commit.
