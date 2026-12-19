# Utilisation

## Interface en ligne de commande

```bash
./build/pasi [--log file] [--strict] [--batch] [--max-steps n] [pseudo.txt]
```

| Option | Description |
| --- | --- |
| `--log file` | Active la journalisation dans le fichier spécifié |
| `--strict` | Active le mode strict (erreurs sur variables non déclarées) |
| `--batch` | Exécution sans interface ncurses (résultat sur stdout) |
| `--max-steps n` | Plafond d'étapes d'exécution (0 = illimité, défaut 1000000) |
| `--help, -h` | Affiche l'aide |

`--log` et `--max-steps` exigent un argument. Une option inconnue ou un second
fichier pseudo-code est rejeté avec un message sur stderr et un code de sortie 1.
Le fichier de log est fermé proprement à la sortie du processus.

## Mode interactif

```bash
./build/pasi data/04_table_multiplication_paires_pour.txt
```

L'interface ncurses affiche trois panneaux : Code, Variables, Résultats, plus une
barre de statut en bas.

### Raccourcis principaux

| Touche | Action |
| --- | --- |
| `Tab` / `Shift+Tab` | Changer le panneau actif |
| `↑` / `↓` | Défiler le panneau actif (ligne par ligne) |
| `Page↑` / `Page↓` | Défiler (page par page) |
| `Origine` / `Fin` | Aller au début / à la fin du panneau |
| `Espace` | Exécuter une étape |
| `a` | Lancer l'auto-exécution |
| `p` | Pause / reprise |
| `r` | Replay (réinitialiser) |
| `b` | Poser / retirer un point d'arrêt |
| `B` | Effacer tous les points d'arrêt |
| `n` | Pas par-dessus (sans entrer dans le corps appelé) |
| `+` / `-` | Accélérer / ralentir |
| `Ctrl+C` | Copier la sélection |
| `Échap` | Effacer la sélection |
| `h` / `?` | Afficher l'aide complète |
| `o` | Ouvrir / charger un autre fichier |
| `q` | Quitter |

**Toutes les touches de commande à caractère simple sont reconfigurables** via
la section `[shortcuts]` du fichier `config.ini`. Les noms de clé et leurs
valeurs par défaut :

| Commande | Clé config.ini | Touche par défaut |
| --- | --- | --- |
| Pas à pas | `step` | Espace |
| Auto-exécution | `run` | `a` |
| Pause / reprise | `pause` | `p` |
| Replay / réinitialiser | `reset` | `r` |
| Quitter | `quit` | `q` |
| Ouvrir un fichier | `open` | `o` |
| Point d'arrêt | `breakpoint` | `b` |
| Effacer tous les points d'arrêt | `clear_breakpoints` | `B` |
| Pas par-dessus | `step_over` | `n` |
| Vitesse + | `speed_up` | `+` |
| Vitesse - | `speed_down` | `-` |
| Wrap lignes longues | `wrap` | `w` |
| Aide complète | `help` | `h` (ou `?`) |
| Copier tout le code | `copy_code` | `1` |
| Copier toutes les variables | `copy_vars` | `2` |
| Copier tous les résultats | `copy_results` | `3` |
| Copier la sélection | `copy_selection` | `Ctrl+C` |
| Effacer la sélection | `clear_selection` | `Échap` |

Exemple de `[shortcuts]` dans `config.ini` :

```ini
[shortcuts]
step=space
run=a
pause=p
reset=r
quit=q
open=o
breakpoint=b
clear_breakpoints=B
step_over=n
speed_up=+
speed_down=-
wrap=w
help=h
copy_code=1
copy_vars=2
copy_results=3
copy_selection=ctrl_c
clear_selection=escape
```

Valeurs spéciales acceptées : `space` (barre d'espace), `escape` (Échap),
`ctrl_c` (Ctrl+C). Une valeur vide conserve la valeur par défaut.

Les touches de navigation spéciales (Tab/Shift+Tab, flèches, PageHaut/
PageBas, Origine/Fin) ne sont pas configurables car elles utilisent des
codes de touches ncurses non représentables par un caractère simple.

La barre de statut affiche toujours les touches par défaut même si les
raccourcis reconfigurés sont personnalisés — les nouvelles touches sont
bien actives, seul leur affichage n'est pas mis à jour.

La barre de statut affiche : panneau actif, vitesse, PC, mode strict,
`frames=<profondeur>` pendant un appel de routine, `bp=<nombre>` pour les points
d'arrêt, `file=<chemin>` quand un fichier est chargé, et `ERR=<n>` dès qu'une
erreur est comptée.

## Mode batch

```bash
# Sans saisie
./build/pasi --batch data/04_table_multiplication_paires_pour.txt

# Avec saisie sur stdin
echo "42" | ./build/pasi --batch mon_algo.txt
```

Le mode `--batch` exécute l'algorithme sans interface ncurses et écrit les
sorties `Afficher` sur stdout en flux (aucune limite de taille). Les
instructions `Lire` lisent depuis stdin. Le code de sortie vaut `0` si aucune
erreur n'a été détectée, `1` sinon. Chaque erreur est détaillée sur stderr au
format `line <ligne>: <message>`.

Un plafond d'étapes d'exécution (`--max-steps`, défaut 1000000) garantit la
terminaison, même sur une boucle infinie. Le dépassement est une erreur comptée
(code de sortie 1). L'EOF sur `Lire` en batch est une erreur comptée qui
arrête l'exécution.

Le binaire `build/pasi-batch` offre exactement le même mode `--batch`, sans
dépendre de ncurses ; lancé sans `--batch`, il refuse explicitement.

## Exemples rapides

```bash
# Exécution interactive sur l'exemple 04
make run

# Exécution avec journalisation
make run-log

# Exécution batch sur l'exemple 04
./build/pasi --batch data/04_table_multiplication_paires_pour.txt
```
