import csv
from collections import defaultdict
import matplotlib.pyplot as plt

CSV_FILE = "resultats_tp3.csv"
data = defaultdict(lambda: defaultdict(lambda: defaultdict(list)))

with open(CSV_FILE, newline="") as f:
    reader = csv.DictReader(f)
    for row in reader:
        sigma = int(row["sigma"])
        minLen = int(row["minLen"])
        maxLen = int(row["maxLen"])
        impl = row["impl"]
        sec = float(row["seconds"])
        data[(minLen, maxLen)][impl][sigma].append(sec)

def mean(xs):
    return sum(xs) / len(xs) if xs else float("nan")

for (minLen, maxLen), impls in sorted(data.items()):
    sigmas = sorted({s for by_sigma in impls.values() for s in by_sigma.keys()})

    plt.figure()
    for impl, by_sigma in sorted(impls.items()):
        ys = [mean(by_sigma[s]) for s in sigmas]
        plt.plot(sigmas, ys, marker="o", label=impl)

    plt.xlabel("Taille de l'alphabet σ")
    plt.ylabel("Temps moyen (s)")
    plt.title(f"Temps vs σ (mots {minLen}-{maxLen})")
    plt.legend()

    out = f"courbe_sigma_{minLen}_{maxLen}.png"
    plt.savefig(out, dpi=200, bbox_inches="tight")
    print("Généré:", out)
