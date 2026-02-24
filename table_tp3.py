import csv
from collections import defaultdict

CSV_FILE = "resultats_tp3.csv"
data = defaultdict(lambda: defaultdict(lambda: defaultdict(list)))

with open(CSV_FILE, newline="") as f:
    for row in csv.DictReader(f):
        sigma = int(row["sigma"])
        minLen = int(row["minLen"])
        maxLen = int(row["maxLen"])
        impl = row["impl"]
        sec = float(row["seconds"])
        data[(minLen, maxLen)][sigma][impl].append(sec)

def mean(xs):
    return sum(xs) / len(xs)

print("| σ | Plage | ac-matrice (s) | ac-hachage (s) |")
print("|---:|:-----:|--------------:|--------------:|")

for (minLen, maxLen) in sorted(data.keys()):
    for sigma in sorted(data[(minLen, maxLen)].keys()):
        m = mean(data[(minLen, maxLen)][sigma]["ac-matrice"])
        h = mean(data[(minLen, maxLen)][sigma]["ac-hachage"])
        print(f"| {sigma} | {minLen}-{maxLen} | {m:.6f} | {h:.6f} |")

