#!/bin/sh
# Rapport de couverture gcov lisible a partir des JSON produits par `make coverage`.
set -u

BUILD_DIR="build/obj-cov"
REPORT_DIR="build/coverage_report"

usage() {
  echo "Usage: $0 [coverage_dir]"
  echo "  coverage_dir : repertoire contenant les *.gcov.json.gz (defaut: build/obj-cov)"
  exit 1
}

[ $# -gt 1 ] && usage
[ $# -eq 1 ] && BUILD_DIR="$1"

if [ ! -d "$BUILD_DIR" ]; then
  echo "Erreur: repertoire de couverture introuvable: $BUILD_DIR" >&2
  echo "Générez les donnees avec: make coverage" >&2
  exit 1
fi

mkdir -p "$REPORT_DIR"

python3 - "$BUILD_DIR" "$REPORT_DIR" <<'PY'
import glob, gzip, json, os, sys

coverage_dir = sys.argv[1]
report_dir = sys.argv[2]

paths = sorted(set(
    glob.glob(os.path.join(coverage_dir, "*.gcov.json.gz")) +
    glob.glob(os.path.join(coverage_dir, "*.c.gcov.json.gz"))
))

if not paths:
    print("Aucun fichier gcov JSON trouve dans", coverage_dir, file=sys.stderr)
    sys.exit(2)

per_file = {}
for path in paths:
    with gzip.open(path, "rt", encoding="utf-8") as handle:
        data = json.load(handle)
    for entry in data.get("files", []):
        name = os.path.basename(entry.get("file", ""))
        lines = [l for l in entry.get("lines", []) if l.get("count") is not None]
        covered = sum(1 for l in lines if l["count"] > 0)
        prev_c, prev_t = per_file.get(name, (0, 0))
        per_file[name] = (prev_c + covered, prev_t + len(lines))

def pct(c, t):
    return 100.0 * c / t if t else 0.0

core_prefixes = ("expr", "parser", "vm", "log", "config", "utils")
core = {n: v for n, v in per_file.items() if n.startswith(core_prefixes)}
other = {n: v for n, v in per_file.items() if not n.startswith(core_prefixes)}

def agg(d):
    c = sum(v[0] for v in d.values())
    t = sum(v[1] for v in d.values())
    return c, t, pct(c, t)

core_c, core_t, core_p = agg(core)
other_c, other_t, other_p = agg(other)
glob_c, glob_t, glob_p = agg(per_file)

report_path = os.path.join(report_dir, "coverage_report.txt")
with open(report_path, "w", encoding="utf-8") as f:
    f.write("=== Rapport de couverture ligne (gcov) ===\n\n")
    f.write(f"Repertoire source: {coverage_dir}\n\n")
    f.write(f"{'Module':<30} {'Couvertes':>10} {'Totales':>10} {'%':>7}\n")
    f.write("-" * 60 + "\n")
    for name in sorted(per_file):
        c, t = per_file[name]
        f.write(f"{name:<30} {c:>10} {t:>10} {pct(c, t):>6.1f}%\n")
    f.write("-" * 60 + "\n")
    f.write(f"{'Coeur (expr/parser/vm/log/config/utils)':<30} {core_c:>10} {core_t:>10} {core_p:>6.1f}%\n")
    f.write(f"{'Autres modules':<30} {other_c:>10} {other_t:>10} {other_p:>6.1f}%\n")
    f.write(f"{'TOTAL':<30} {glob_c:>10} {glob_t:>10} {glob_p:>6.1f}%\n")
    f.write(f"\nSeuils gate: coeur >= 88.0 %, global >= 69.0 %\n")
    f.write(f"Gate coeur: {'OK' if core_p >= 88.0 else 'ECHEC'}\n")
    f.write(f"Gate global: {'OK' if glob_p >= 69.0 else 'ECHEC'}\n")

print(f"Rapport ecrit: {report_path}")
with open(report_path, "r", encoding="utf-8") as f:
    print(f.read())
PY
