#!/bin/sh
# Rejoue un entree corpus fuzz (ou tout le corpus) contre le harnais fuzz_parser.
# Usage: $0 [fichier_corpus | repertoire_corpus]
# Sans argument, rejoue tout le corpus initial data/ puis build/fuzz_corpus/ si present.
set -u

HARNESS="build/fuzz_parser"
CORPUS_DEFAULT="data"
FUZZ_CORPUS="build/fuzz_corpus"

usage() {
  echo "Usage: $0 [fichier | repertoire]"
  echo "  fichier      : entree fuzz a rejouer (stdin si '-')"
  echo "  repertoire   : rejoue tous les fichiers du repertoire"
  echo "  (defaut)     : rejoue data/ puis build/fuzz_corpus/ s'ils existent"
  exit 1
}

build_harness() {
  if [ ! -x "$HARNESS" ]; then
    echo "Construction du harnais fuzz_parser..."
    make fuzz >/dev/null 2>&1 || {
      echo "Echec de la construction du harnais (clang/libFuzzer requis)." >&2
      return 1
    }
  fi
  return 0
}

replay_file() {
  file="$1"
  if [ "$file" = "-" ]; then
    "$HARNESS" -max_total_time=0 2>&1 | head -5
    return 0
  fi
  if [ ! -f "$file" ]; then
    echo "Fichier introuvable: $file" >&2
    return 1
  fi
  echo "--- Replay: $file ---"
  "$HARNESS" -max_total_time=0 "$file" 2>&1
  return $?
}

replay_dir() {
  dir="$1"
  if [ ! -d "$dir" ]; then
    return 0
  fi
  count=0
  for f in $(ls "$dir"/* 2>/dev/null | sort); do
    [ -f "$f" ] || continue
    replay_file "$f" >/dev/null 2>&1
    count=$((count + 1))
  done
  echo "$dir: $count entree(s) rejouee(s)"
}

[ $# -gt 1 ] && usage

build_harness || exit 1

if [ $# -eq 1 ]; then
  target="$1"
  if [ -f "$target" ]; then
    replay_file "$target"
    exit $?
  elif [ -d "$target" ]; then
    replay_dir "$target"
    exit 0
  else
    echo "Cible introuvable: $target" >&2
    exit 1
  fi
fi

# Defaut: rejoue le corpus initial puis le corpus fuzz si present
replay_dir "$CORPUS_DEFAULT"
if [ -d "$FUZZ_CORPUS" ]; then
  replay_dir "$FUZZ_CORPUS"
fi
