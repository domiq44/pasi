#!/bin/sh
# Lance la chaine qualité complete : format, lint, cppcheck, sanitize, tests, integration, couverture.
# Retourne 0 si tout succes, non-nul en cas d'echec.
set -u

STATUS=0

step() {
  echo "===== $1 ====="
}

run() {
  echo "> $*"
  "$@"
  status=$?
  if [ $status -ne 0 ]; then
    echo "ECHEC: $* (code $status)"
    STATUS=1
  else
    echo "OK: $*"
  fi
  return $status
}

step "Build"
run make

step "Format (clang-format)"
run make format

step "Format check (git diff --exit-code)"
run sh -c 'git diff --exit-code'

step "Lint (clang-tidy)"
run make lint

step "Cppcheck"
run make cppcheck

step "Tests unitaires (coeur, headless)"
run sh -c 'ALGO_HEADLESS=1 make test-core'

step "Tests d'integration (pasi + pasi-batch)"
run make test-integration

step "Sanitize (ASan + UBSan)"
run make sanitize

step "Couverture (gate bloquant)"
run make coverage

step "Resultat"
if [ $STATUS -eq 0 ]; then
  echo "QUALITE: TOUTES LES VERIFICATIONS SONT VERTES"
else
  echo "QUALITE: AU MOINS UNE VERIFICATION A ECHOUE"
fi

exit $STATUS
