# TP3 - Aho-Corasick

## Compilation

```sh
make
```

## Utilisation

```sh
./genere-texte <longueur> <tailleAlphabet> > texte.txt
./genere-mots <nbMots> <minLen> <maxLen> <tailleAlphabet> > mots.txt
./ac-matrice mots.txt texte.txt
./ac-hachage mots.txt texte.txt
```

Les programmes `ac-matrice` et `ac-hachage` affichent uniquement le nombre total
d'occurrences.
