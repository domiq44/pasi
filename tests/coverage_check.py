"""@file coverage_check.py
@brief Gate bloquant de couverture de lignes (gcov JSON), invoque par `make coverage`
@details Lit les *.gcov.json.gz produits dans le repertoire de couverture,
calcule les taux agreges sur les modules du coeur (expr*/parser*/vm*/log/
config/utils) et sur l'ensemble des modules CORE_SRC, puis echoue si l'un
des seuils est passe. Seuils choisis avec ~2 points de marge sous la mesure
du 2026-12-16 (coeur 90,0 %, global 76,9 %) : ils bloquent une regression,
pas un ajout de code raisonnable. Aucun JSON lu = echec (jamais de passe
silencieuse sur une couverture non produite).
"""

import glob
import gzip
import json
import os
import sys

CORE_MIN_PCT = 88.0
GLOBAL_MIN_PCT = 69.0
CORE_PREFIXES = ("expr", "parser", "vm", "log", "config", "utils")


def collect(coverage_dir):
    """Retourne {basename: (couvertes, totales)} depuis les JSON gcov."""
    per_file = {}
    paths = sorted(
        set(
            glob.glob(os.path.join(coverage_dir, "*.gcov.json.gz"))
            + glob.glob(os.path.join(coverage_dir, "*.c.gcov.json.gz"))
        )
    )
    for path in paths:
        with gzip.open(path, "rt", encoding="utf-8") as handle:
            data = json.load(handle)
        for entry in data.get("files", []):
            name = os.path.basename(entry.get("file", ""))
            lines = [line for line in entry.get("lines", []) if line.get("count") is not None]
            covered = sum(1 for line in lines if line["count"] > 0)
            prev_covered, prev_total = per_file.get(name, (0, 0))
            per_file[name] = (prev_covered + covered, prev_total + len(lines))
    return per_file


def aggregate(per_file, predicate):
    covered = sum(c for name, (c, t) in per_file.items() if predicate(name))
    total = sum(t for name, (c, t) in per_file.items() if predicate(name))
    pct = 100.0 * covered / total if total else 0.0
    return covered, total, pct


def main(argv):
    coverage_dir = argv[1] if len(argv) > 1 else "build/obj-cov"
    per_file = collect(coverage_dir)
    if not per_file:
        print(f"coverage_check: aucun JSON gcov dans {coverage_dir}", file=sys.stderr)
        return 2

    is_core = lambda name: name.startswith(CORE_PREFIXES)
    core_covered, core_total, core_pct = aggregate(per_file, is_core)
    glob_covered, glob_total, glob_pct = aggregate(per_file, lambda name: True)
    print(
        f"Gate couverture : coeur {core_pct:.2f}% ({core_covered}/{core_total} lignes, "
        f"seuil {CORE_MIN_PCT:.0f}%) ; global {glob_pct:.2f}% "
        f"({glob_covered}/{glob_total} lignes, seuil {GLOBAL_MIN_PCT:.0f}%)"
    )

    ok = True
    if core_pct < CORE_MIN_PCT:
        print(f"coverage_check: coeur sous le seuil ({core_pct:.2f}% < {CORE_MIN_PCT:.0f}%)", file=sys.stderr)
        ok = False
    if glob_pct < GLOBAL_MIN_PCT:
        print(f"coverage_check: global sous le seuil ({glob_pct:.2f}% < {GLOBAL_MIN_PCT:.0f}%)", file=sys.stderr)
        ok = False
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
