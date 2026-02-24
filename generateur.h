#ifndef GENERATEUR_H
#define GENERATEUR_H

#include <stdio.h>

void generer_texte(long longueur, int taille_alpha, FILE *out);
void generer_mots(int nb_mots, int min_len, int max_len, int taille_alpha, FILE *out);

#endif
