#!/usr/bin/env bash
set -euo pipefail

# Nombre de répétitions pour chaque mesure (moyenne)
R=3

# Paramètres demandés
TEXT_LEN=5000000
SIGMAS=(2 4 20 70)
SETS=("5 15" "15 30" "30 60")

CSV="resultats_tp3.csv"

make

echo "sigma,minLen,maxLen,impl,run,seconds" > "$CSV"

echo "=== Génération des 4 textes (longueur ${TEXT_LEN}) ==="
for sigma in "${SIGMAS[@]}"; do
  tfile="texte_sigma${sigma}.txt"
  echo "[GEN] $tfile"
  ./genere-texte "$TEXT_LEN" "$sigma" > "$tfile"
done

echo "=== Génération des 12 ensembles de mots (100 mots) ==="
for sigma in "${SIGMAS[@]}"; do
  for mm in "${SETS[@]}"; do
    minLen=$(echo "$mm" | awk '{print $1}')
    maxLen=$(echo "$mm" | awk '{print $2}')
    wfile="mots_sigma${sigma}_${minLen}_${maxLen}.txt"
    echo "[GEN] $wfile"
    ./genere-mots 100 "$minLen" "$maxLen" "$sigma" > "$wfile"
  done
done

measure_one () {
  local impl="$1" wfile="$2" tfile="$3"
  local tmp
  tmp="$(mktemp)"
  /usr/bin/time -f "%e" -o "$tmp" "./$impl" "$wfile" "$tfile" > /dev/null
  cat "$tmp"
  rm -f "$tmp"
}

echo "=== Bench 4 textes × 3 ensembles × 2 implémentations × R=${R} ==="

for sigma in "${SIGMAS[@]}"; do
  tfile="texte_sigma${sigma}.txt"

  for mm in "${SETS[@]}"; do
    minLen=$(echo "$mm" | awk '{print $1}')
    maxLen=$(echo "$mm" | awk '{print $2}')
    wfile="mots_sigma${sigma}_${minLen}_${maxLen}.txt"

    echo "[RUN] sigma=$sigma, mots=[${minLen},${maxLen}]"

    for impl in "ac-matrice" "ac-hachage"; do
      for run in $(seq 1 "$R"); do
        sec=$(measure_one "$impl" "$wfile" "$tfile")
        echo "${sigma},${minLen},${maxLen},${impl},${run},${sec}" >> "$CSV"
      done
    done

    # Vérification cohérence (hors timing)
    c1=$(./ac-matrice "$wfile" "$tfile")
    c2=$(./ac-hachage "$wfile" "$tfile")
    if [[ "$c1" != "$c2" ]]; then
      echo "ERREUR: compteurs différents pour sigma=$sigma [${minLen},${maxLen}] : $c1 vs $c2" >&2
      exit 1
    fi
  done
done

echo "OK - CSV généré: $CSV"
