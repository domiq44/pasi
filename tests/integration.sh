#!/bin/sh
# Tests d'intégration du mode batch : vérifient stdout ET code de sortie
# du binaire ./build/pasi (la suite unitaire C ne couvre pas main.c).
# Usage : sh tests/integration.sh [chemin_vers_pasi]

set -u

BIN=${1:-./build/pasi}
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT INT TERM

passed=0
failed=0

# check_result <description> <statut attendu> <sortie attendue> <statut réel> <sortie réelle>
check_result() {
  if [ "$2" = "$4" ] && [ "$3" = "$5" ]; then
    passed=$((passed + 1))
    printf 'ok - %s\n' "$1"
  else
    failed=$((failed + 1))
    printf 'FAIL - %s\n  attendu: statut=%s sortie=%s\n  obtenu:  statut=%s sortie=%s\n' \
      "$1" "$2" "$3" "$4" "$5" >&2
  fi
}

# Programme valide avec égalité en condition (régression P0) : statut 0.
printf 'Algorithm T\nVariable x : integer\nDebut\nx <- 1\nSi x = 1 Alors\n  Afficher "oui"\nSinon\n  Afficher "non"\nFinSi\nFin\n' \
  > "$TMP_DIR/valid.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/valid.txt" 2>/dev/null)
status=$?
check_result "batch valide, égalité en condition" 0 "oui" "$status" "$output"

# Erreur stricte (variable non déclarée lue) : statut 1.
printf 'Algorithm T\nDebut\nAfficher y\nFin\n' > "$TMP_DIR/strict.txt"
output=$(timeout 5 "$BIN" --batch --strict "$TMP_DIR/strict.txt" 2>/dev/null)
status=$?
check_result "batch --strict, variable non déclarée" 1 "0" "$status" "$output"

# Division par zéro : statut 1.
printf 'Algorithm T\nVariable x : integer\nDebut\nx <- 5 / 0\nAfficher x\nFin\n' \
  > "$TMP_DIR/div0.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/div0.txt" 2>/dev/null)
status=$?
check_result "batch, division par zéro" 1 "0" "$status" "$output"

# Bloc orphelin détecté au parsing : statut 1, exécution terminée.
printf 'Algorithm T\nDebut\nAfficher "hi"\nFinTantQue\nAfficher "end"\nFin\n' \
  > "$TMP_DIR/orphan.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/orphan.txt" 2>/dev/null)
status=$?
check_result "batch, FinTantQue orphelin" 1 "$(printf 'hi\nend')" "$status" "$output"

# Saisie stdin en batch : statut 0 et valeur lue.
printf 'Algorithm T\nVariable x : integer\nDebut\nLire x\nAfficher x\nFin\n' \
  > "$TMP_DIR/input.txt"
output=$(printf '42\n' | timeout 5 "$BIN" --batch "$TMP_DIR/input.txt" 2>/dev/null)
status=$?
check_result "batch, Lire depuis stdin" 0 "42" "$status" "$output"

# Boucle infinie bornée par --max-steps : statut 1, terminaison rapide.
printf 'Algorithm T\nVariable x : integer\nDebut\nx <- 0\nTantQue Vrai Faire\n  x <- x + 1\nFinTantQue\nFin\n' \
  > "$TMP_DIR/infinite.txt"
output=$(timeout 5 "$BIN" --batch --max-steps 1000 "$TMP_DIR/infinite.txt" 2>/dev/null)
status=$?
check_result "batch, boucle infinie bornée par --max-steps" 1 "" "$status" "$output"

# Lire sur EOF (stdin vide) : erreur comptée, exécution arrêtée, statut 1.
printf 'Algorithm T\nVariable x : integer\nDebut\nLire x\nAfficher x\nFin\n' \
  > "$TMP_DIR/eof.txt"
output=$(printf '' | timeout 5 "$BIN" --batch "$TMP_DIR/eof.txt" 2>/dev/null)
status=$?
check_result "batch, Lire sur EOF" 1 "" "$status" "$output"

# Assignation typée incompatible : erreur comptée, variable inchangée.
printf 'Algorithm T\nVariable x : integer\nDebut\nx <- 5\nx <- "abc"\nAfficher x\nFin\n' \
  > "$TMP_DIR/type_mismatch.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/type_mismatch.txt" 2>/dev/null)
status=$?
check_result "batch, assignation incompatible rejetée" 1 "5" "$status" "$output"

# Débordement entier : saturation + erreur comptée.
printf 'Algorithm T\nDebut\nAfficher 2147483647 + 1\nFin\n' \
  > "$TMP_DIR/overflow.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/overflow.txt" 2>/dev/null)
status=$?
check_result "batch, débordement entier saturé" 1 "2147483647" "$status" "$output"

# Court-circuit : les divisions par zéro des branches mortes ne comptent
# aucune erreur (statut 0).
printf 'Algorithm T\nDebut\nAfficher Faux et (1/0=0)\nAfficher Vrai ou (1/0=0)\nFin\n' \
  > "$TMP_DIR/short_circuit.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/short_circuit.txt" 2>/dev/null)
status=$?
check_result "batch, court-circuit et/ou" 0 "$(printf 'Faux\nVrai')" "$status" "$output"

# Pas nul : erreur comptée au parsing, pas de 1 appliqué, statut 1.
printf 'Algorithm T\nVariable i : integer\nDebut\nPour i de 1 a 3 pas 0\n  Afficher i\nFinPour\nFin\n' \
  > "$TMP_DIR/pas_zero.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/pas_zero.txt" 2>/dev/null)
status=$?
check_result "batch, pas 0 rejeté" 1 "$(printf '1\n2\n3')" "$status" "$output"

# Fin final manquant : erreur comptée au parsing, la boucle Pour se termine
# normalement (pas de répétition jusqu'au budget d'étapes), statut 1.
printf 'Algorithm T\nVariable i : integer\nDebut\nPour i de 1 a 3\n  Afficher i\nFinPour\n' \
  > "$TMP_DIR/missing_fin.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/missing_fin.txt" 2>/dev/null)
status=$?
check_result "batch, Fin final manquant rejeté" 1 "$(printf '1\n2\n3')" "$status" "$output"

# Sortie longue en flux (P1) : 500 lignes de 11 octets = 5500 octets > tampon
# interactif de 4096. En batch, tout est écrit sur stdout, statut 0.
printf 'Algorithm T\nVariable i : integer\nDebut\nPour i de 1 a 500\n  Afficher "0123456789"\nFinPour\nFin\n' \
  > "$TMP_DIR/streaming.txt"
timeout 5 "$BIN" --batch "$TMP_DIR/streaming.txt" > "$TMP_DIR/streaming.out" 2>/dev/null
status=$?
output_len=$(wc -c < "$TMP_DIR/streaming.out")
if [ "$status" = 0 ] && [ "$output_len" -eq 5500 ]; then
  passed=$((passed + 1))
  printf 'ok - batch, sortie longue en flux sans troncature\n'
else
  failed=$((failed + 1))
  printf 'FAIL - batch, sortie longue en flux sans troncature\n  attendu: statut=0 taille=5500\n  obtenu:  statut=%s taille=%s\n' "$status" "$output_len" >&2
fi

# Gros programme : 600 instructions Afficher séquentielles.
{
  printf 'Algorithm T\nDebut\n'
  i=1
  while [ "$i" -le 600 ]; do
    printf 'Afficher %s\n' "$i"
    i=$((i + 1))
  done
  printf 'Fin\n'
} > "$TMP_DIR/big.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/big.txt" 2>/dev/null)
status=$?
line_count=$(printf '%s\n' "$output" | wc -l)
first_line=$(printf '%s\n' "$output" | head -n 1)
last_line=$(printf '%s\n' "$output" | tail -n 1)
if [ "$status" = 0 ] && [ "$line_count" = 600 ] && [ "$first_line" = 1 ] && [ "$last_line" = 600 ]; then
  passed=$((passed + 1))
  printf 'ok - batch, gros programme (600 instructions)\n'
else
  failed=$((failed + 1))
  printf 'FAIL - batch, gros programme (600 instructions)\n  obtenu: statut=%s lignes=%s première=%s dernière=%s\n' "$status" "$line_count" "$first_line" "$last_line" >&2
fi

# Fichier source > 1 Mio : accepte par la lecture par morceaux (P3),
# pas de rejet pour cause de taille. Le contenu est invalide (des 'a')
# donc le parsing compte des erreurs, mais file_load ne doit pas rejeter
# pour cause de taille.
head -c 1100000 /dev/zero | tr '\0' 'a' > "$TMP_DIR/too_big.txt"
timeout 5 "$BIN" --batch "$TMP_DIR/too_big.txt" > /dev/null 2> "$TMP_DIR/too_big.err"
status=$?
if ! grep -q "file too large" "$TMP_DIR/too_big.err"; then
  passed=$((passed + 1))
  printf 'ok - batch, fichier > 1 Mio accepte (lecture par morceaux)\n'
else
  failed=$((failed + 1))
  printf 'FAIL - batch, fichier > 1 Mio devrait etre accepte\n  attendu: pas de rejet "file too large"\n  obtenu:  statut=%s\n' "$status" >&2
fi

# Régression P0 (crash) : table de variables pleine puis boucle Pour sur une
# variable non déclarée. add_var() retourne NULL : la VM doit compter une
# erreur et terminer proprement (statut 1), jamais segfault (statut 139).
{
  printf 'Algorithm T\nDebut\n'
  i=0
  while [ "$i" -lt 256 ]; do
    printf 'Variable v%s : entier\n' "$i"
    i=$((i + 1))
  done
  printf 'Pour i de 1 a 3\nAfficher i\nFinPour\nFin\n'
} > "$TMP_DIR/var_table_full.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/var_table_full.txt" 2>/dev/null)
status=$?
check_result "batch, boucle Pour table pleine sans crash" 1 "" "$status" "$output"

# Régression P0 : notation scientifique évaluée (1e3 = 1000.0, affiché "1000").
printf 'Algorithm T\nDebut\nAfficher 1e3\nFin\n' > "$TMP_DIR/scientific.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/scientific.txt" 2>/dev/null)
status=$?
check_result "batch, notation scientifique 1e3" 0 "1000" "$status" "$output"

# Régression P0 : parenthèse non fermée = erreur comptée (statut 1), pas de
# valeur silencieuse.
printf 'Algorithm T\nDebut\nAfficher (2 + 3\nFin\n' > "$TMP_DIR/missing_paren.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/missing_paren.txt" 2>/dev/null)
status=$?
check_result "batch, parenthese non fermee rejetee" 1 "5" "$status" "$output"

# Régression P0 : caractère inattendu dans une expression = erreur comptée.
printf 'Algorithm T\nVariable x : integer\nDebut\nx <- @\nAfficher x\nFin\n' \
  > "$TMP_DIR/invalid_char.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/invalid_char.txt" 2>/dev/null)
status=$?
check_result "batch, caractere invalide rejete" 1 "0" "$status" "$output"

# Régression P0 : identifiant commençant par un mot-clé ("format" vs "for")
# doit rester une variable ordinaire.
printf 'Algorithm T\nVariable format : integer\nDebut\nformat <- 9\nAfficher format\nFin\n' \
  > "$TMP_DIR/keyword_prefix.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/keyword_prefix.txt" 2>/dev/null)
status=$?
check_result "batch, identifiant prefixe par un mot-cle" 0 "9" "$status" "$output"

# Régression P0 : condition Jusqu'a commençant par 'a' (ne pas manger le 'a').
printf "Algorithm T\nVariable alpha, c : integer\nDebut\nalpha <- 0\nc <- 0\nRepeter\n  c <- c + 1\n  alpha <- alpha + 1\nJusqu'a alpha >= 3\nAfficher c\nFin\n" \
  > "$TMP_DIR/until_alpha.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/until_alpha.txt" 2>/dev/null)
status=$?
check_result "batch, Jusqu'a avec condition en a" 0 "3" "$status" "$output"

# P1 : les erreurs comptées sont détaillées sur stderr avec la ligne source
# réelle et le message, en plus du résumé écrit par main.
printf 'Algorithm T\nVariable x : reel\nDebut\nx <- 1 / 0\nAfficher x\nFin\n' \
  > "$TMP_DIR/diagnostics.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/diagnostics.txt" 2>"$TMP_DIR/diagnostics.err")
status=$?
if [ "$status" = 1 ] && [ "$output" = "0" ] &&
  grep -q "line 4: division by zero" "$TMP_DIR/diagnostics.err"; then
  passed=$((passed + 1))
  printf 'ok - batch, diagnostic stderr avec ligne source\n'
else
  failed=$((failed + 1))
  printf 'FAIL - batch, diagnostic stderr avec ligne source\n  attendu: statut=1 sortie=0 stderr="line 4: ..."\n  obtenu:  statut=%s sortie=%s stderr=%s\n' "$status" "$output" "$(cat "$TMP_DIR/diagnostics.err")"
fi

# P1 : un commentaire après le Fin final ne doit plus invalider le programme.
printf 'Algorithm T\nDebut\nAfficher 42\nFin\n// commentaire final\n' \
  > "$TMP_DIR/trailing_comment.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/trailing_comment.txt" 2>/dev/null)
status=$?
check_result "batch, commentaire apres le Fin" 0 "42" "$status" "$output"

# P1 : identifiant accentué (UTF-8) lu comme un seul nom de variable.
printf 'Algorithm T\nVariable café : entier\nDebut\ncafé <- 40 + 2\nAfficher café\nFin\n' \
  > "$TMP_DIR/accented_ident.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/accented_ident.txt" 2>/dev/null)
status=$?
check_result "batch, identifiant accentue" 0 "42" "$status" "$output"

# --log sans argument (en fin de ligne) : erreur d'usage explicite, statut 1,
# et surtout pas de tentative d'ouvrir un fichier littéralement nommé "--log".
timeout 5 "$BIN" --batch "$TMP_DIR/valid.txt" --log > /dev/null 2> "$TMP_DIR/log_no_arg.err"
status=$?
if [ "$status" = 1 ] && grep -q -- "--log requires a file argument" "$TMP_DIR/log_no_arg.err"; then
  passed=$((passed + 1))
  printf 'ok - --log sans argument rejeté\n'
else
  failed=$((failed + 1))
  printf 'FAIL - --log sans argument rejeté\n  attendu: statut=1 et message "--log requires a file argument"\n  obtenu:  statut=%s stderr=%s\n' "$status" "$(cat "$TMP_DIR/log_no_arg.err")" >&2
fi

# --log vers un répertoire inexistant : erreur visible, statut 1 (pas d'exécution silencieuse).
timeout 5 "$BIN" --batch --log "$TMP_DIR/no_such_dir/log.txt" "$TMP_DIR/valid.txt" > /dev/null 2> "$TMP_DIR/log_unwritable.err"
status=$?
if [ "$status" = 1 ] && grep -q "impossible d'ouvrir le fichier de log" "$TMP_DIR/log_unwritable.err"; then
  passed=$((passed + 1))
  printf 'ok - --log non ouvrable rejeté\n'
else
  failed=$((failed + 1))
  printf 'FAIL - --log non ouvrable rejeté\n  attendu: statut=1 et message "impossible d'"'"'ouvrir le fichier de log"\n  obtenu:  statut=%s stderr=%s\n' "$status" "$(cat "$TMP_DIR/log_unwritable.err")" >&2
fi

# --max-steps sans argument : même traitement explicite.
timeout 5 "$BIN" --batch "$TMP_DIR/valid.txt" --max-steps > /dev/null 2> "$TMP_DIR/max_steps_no_arg.err"
status=$?
if [ "$status" = 1 ] && grep -q -- "--max-steps requires an argument" "$TMP_DIR/max_steps_no_arg.err"; then
  passed=$((passed + 1))
  printf 'ok - --max-steps sans argument rejeté\n'
else
  failed=$((failed + 1))
  printf 'FAIL - --max-steps sans argument rejeté\n  attendu: statut=1 et message "--max-steps requires an argument"\n  obtenu:  statut=%s stderr=%s\n' "$status" "$(cat "$TMP_DIR/max_steps_no_arg.err")" >&2
fi

# Option inconnue : rejet explicite plutôt que prise pour un nom de fichier.
timeout 5 "$BIN" --batch --bogus "$TMP_DIR/valid.txt" > /dev/null 2> "$TMP_DIR/unknown_opt.err"
status=$?
if [ "$status" = 1 ] && grep -q "option inconnue" "$TMP_DIR/unknown_opt.err"; then
  passed=$((passed + 1))
  printf 'ok - option inconnue rejetée\n'
else
  failed=$((failed + 1))
  printf 'FAIL - option inconnue rejetée\n  attendu: statut=1 et message "option inconnue"\n  obtenu:  statut=%s stderr=%s\n' "$status" "$(cat "$TMP_DIR/unknown_opt.err")" >&2
fi

# Deux fichiers pseudo-code : le second ne doit pas écraser silencieusement le premier.
timeout 5 "$BIN" --batch "$TMP_DIR/valid.txt" "$TMP_DIR/valid.txt" > /dev/null 2> "$TMP_DIR/two_files.err"
status=$?
if [ "$status" = 1 ] && grep -q "un seul fichier" "$TMP_DIR/two_files.err"; then
  passed=$((passed + 1))
  printf 'ok - fichiers multiples rejetés\n'
else
  failed=$((failed + 1))
  printf 'FAIL - fichiers multiples rejetés\n  attendu: statut=1 et message "un seul fichier"\n  obtenu:  statut=%s stderr=%s\n' "$status" "$(cat "$TMP_DIR/two_files.err")" >&2
fi

# Commentaires en fin de ligne (// et #) et // dans une chaîne littérale.
printf '%s\n' 'Algorithm Inl' 'Debut' 'Afficher 1 // un' 'Afficher "a//b" # deux' 'Fin' > "$TMP_DIR/inline_comments.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/inline_comments.txt" 2>/dev/null)
status=$?
check_result "batch, commentaires en ligne" 0 "1
a//b" "$status" "$output"

# Tableau : déclaration, écriture/lecture indexées et boucle.
printf '%s\n' 'Algorithm Tab' 'Variable t[3] : entier' 'Variable i, s : entier' 'Debut' 'Pour i de 0 a 2' ' t[i] <- i * 10' 'FinPour' 'Pour i de 0 a 2' ' s <- s + t[i]' 'FinPour' 'Afficher s' 'Fin' > "$TMP_DIR/array_loop.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/array_loop.txt" 2>/dev/null)
status=$?
check_result "batch, tableau et boucles" 0 "30" "$status" "$output"

# Appel à une routine indéfinie en expression : erreur comptée, statut 1.
printf '%s\n' 'Algorithm T' 'Variable r : entier' 'Debut' 'r <- foo(3)' 'Afficher r' 'Fin' > "$TMP_DIR/undef_routine.txt"
output=$(timeout 5 "$BIN" --batch --strict "$TMP_DIR/undef_routine.txt" 2>/dev/null)
status=$?
check_result "batch, appel de routine indéfinie rejeté" 1 "0" "$status" "$output"

# Panel fonctions/procédures/enregistrements (data/33 à 50) : exécution
# --strict complète des variantes courte et longues, statut 0 et ligne
# finale caractéristique présente dans la sortie.
check_panel() {
  output=$(timeout 5 "$BIN" --batch --strict "$2" 2>/dev/null)
  status=$?
  case "$output" in
    *"$3"*)
      if [ "$status" -eq 0 ]; then
        passed=$((passed + 1))
        printf 'ok - %s\n' "$1"
        return
      fi
      ;;
  esac
  failed=$((failed + 1))
  printf 'FAIL - %s\n  attendu: statut=0 sortie contenant "%s"\n  obtenu:  statut=%s sortie=%s\n' "$1" "$3" "$status" "$output" >&2
}
check_panel "batch, panel fonctions (data/33)" "data/33_fonctions_carre_et_cube.txt" "Resultat :  33"
check_panel "batch, panel bulletin (data/48)" "data/48_bulletin_classe_complet.txt" "Meilleur :  Alice"
check_panel "batch, panel segments (data/50)" "data/50_analyse_segments_complet.txt" "Le plus long : AB"

# Régression P0 : exécution des 50 exemples de data/ en mode batch --strict,
# code de sortie attendu 0 pour tous (cf. data/README.md).
# Certains exemples requièrent une saisie stdin (documentée dans data/README.md).
run_example() {
  example="$1"
  stdin_data="$2"
  output=$(printf '%s' "$stdin_data" | timeout 5 "$BIN" --batch --strict "$example" 2>/dev/null)
  status=$?
  if [ "$status" -eq 0 ]; then
    passed=$((passed + 1))
    printf 'ok - batch --strict, %s\n' "$(basename "$example")"
  else
    failed=$((failed + 1))
    printf 'FAIL - batch --strict, %s\n  attendu: statut=0\n  obtenu:  statut=%s sortie=%s\n' \
      "$(basename "$example")" "$status" "$output" >&2
  fi
}

for example in data/??_*.txt; do
  [ -f "$example" ] || continue
  case "$example" in
    data/09_*) stdin_data='7
Alice' ;;
    data/10_*) stdin_data='50
30
42' ;;
    data/11_*) stdin_data='4
10
12.5
14
15.5' ;;
    data/14_*) stdin_data='10
2
5
3
0
50' ;;
    data/16_*) stdin_data='1000
100
5
2
3000' ;;
    data/19_*) stdin_data='5
3
7
0' ;;
    data/20_*) stdin_data='4
2' ;;
    data/22_*) stdin_data='un
deux
trois
quatre
cinq' ;;
    data/25_*) stdin_data='48
18' ;;
    data/26_*) stdin_data='255
16' ;;
    data/27_*) stdin_data='7' ;;
    data/28_*) stdin_data='1
10
5
5' ;;
    data/29_*) stdin_data='1234321
3' ;;
    *) stdin_data='' ;;
  esac
  run_example "$example" "$stdin_data"
done

printf '\nIntegration: %d passed, %d failed\n' "$passed" "$failed"
[ "$failed" -eq 0 ]
