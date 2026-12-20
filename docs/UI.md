# Interface ncurses

## Vue d'ensemble

L'interface interactive affiche trois panneaux :

- **Code** (gauche) : fichier chargé avec coloration syntaxique française et anglaise
- **Variables** (haut-droit) : variables et leurs valeurs, préfixés `[fN]` dans les frames d'appels
- **Résultats** (bas-droit) : sorties `Afficher`
- **Barre de statut** (bas) : panneau actif, vitesse, PC, mode strict, `frames`, `bp`, `file`, `ERR`

Le panneau actif est indiqué en gras avec l'indicateur `^v`. Les lignes sélectionnées apparaissent en vidéo inverse.

## Raccourcis clavier

| Touche | Action |
| --- | --- |
| `Tab` / `Shift+Tab` | Changer le panneau actif (Code → Variables → Résultats) |
| `↑` / `↓` | Défiler le panneau actif (ligne par ligne) |
| `Shift+↑` / `Shift+↓` | Sélectionner du texte (étendre la sélection) |
| `Page↑` / `Page↓` | Défiler (page par page) |
| `Origine` / `Fin` | Aller au début / à la fin du panneau |
| `Ctrl+C` | Copier la sélection dans le presse-papiers système |
| `Échap` | Effacer la sélection |
| `w` (panneau Variables/Résultats) | Basculer le wrap des longues lignes (marqueur `>`) |
| `Espace` | Exécuter une étape |
| `a` | Lancer l'auto-exécution |
| `p` | Pause / reprise |
| `r` | Replay (réinitialiser) |
| `b` | Poser / retirer un point d'arrêt sur la ligne sélectionnée (marqueur `B`) |
| `B` | Effacer tous les points d'arrêt du fichier courant |
| `n` | Pas par-dessus : exécuter l'appel sans s'arrêter dans le corps |
| `+` / `-` | Accélérer / ralentir |
| `1` / `2` / `3` | Copier tout le code / variables / résultats dans le presse-papiers |
| `h` / `?` | Afficher l'aide complète (fenêtre modale) |
| `o` | Ouvrir / charger un autre fichier pseudo-code |
| `q` | Quitter |

### Points d'arrêt

`b` pose ou retire un point d'arrêt sur la ligne courante. L'auto-exécution (`a`)
s'y arrête et met en pause. La reprise consomme l'arrêt pour ne pas boucler dessus.
Les points d'arrêt survivent au replay (`r`) mais sont effacés au chargement d'un
autre fichier (`o`).

### Presse-papiers

`Ctrl+C` copie vers le presse-papiers système via `xclip` sous Linux, `pbcopy`
sous macOS ; sans effet si aucun des deux n'est installé. Les raccourcis `1`/`2`/`3`
copient tout le contenu du panneau correspondant.

## Configuration

Au premier lancement interactif, un fichier de configuration est généré dans
`~/.config/pasi/config.ini` (ou `$XDG_CONFIG_HOME/pasi/config.ini`).

```ini
[colors]
code_fg=blue
code_bg=black
var_fg=green
var_bg=black
result_fg=yellow
result_bg=black
status_fg=white
status_bg=black
kw_fg=cyan
kw_bg=black
type_fg=magenta
type_bg=black
str_fg=green
str_bg=black
num_fg=yellow
num_bg=black
op_fg=red
op_bg=black
var_fg2=white
var_bg2=black
bool_fg=cyan
bool_bg=black
builtin_fg=magenta
builtin_bg=black
comment_fg=blue
comment_bg=black

[shortcuts]
step=space
run=a
pause=p
reset=r
quit=q

[browser]
last_dir=/home/utilisateur
```

Les valeurs de couleur acceptées sont `black`, `red`, `green`, `yellow`, `blue`,
`magenta`, `cyan` et `white`. Une valeur invalide est ignorée (valeur par défaut
conservée). Chaque raccourci est un caractère unique, sauf `space` pour la barre
d'espace. Les raccourcis reconfigurés sont bien actifs ; seul leur affichage dans
la barre de statut n'est pas mis à jour.

## Navigateur de fichiers

La touche `o` ouvre un navigateur de fichiers. L'option `last_dir` dans
`[browser]` stocke le dernier répertoire ouvert. Une entrée `..` permet de
remonter au répertoire parent.

## Coloration syntaxique

13 paires de couleurs ncurses (paires 5–13) pour le code : mots-clés de contrôle,
types, chaînes, nombres, opérateurs, identificateurs, booléens, opérateurs
logiques en mots, commentaires. Toutes configurables via `config.ini`.
