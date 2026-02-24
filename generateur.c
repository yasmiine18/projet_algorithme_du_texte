#include "generateur.h"

#include <stdlib.h>
#include <string.h>

static const char alphabet_base[] =
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "0123456789"
    ".,;:?!-+*/=()[]{}<>@#%&";

// alphabet de base : on prendra uniquement les taille_alpha premiers caractères
// ça permet de simuler un alphabet de taille variable sans avoir à le reconstruire

static int clamp_alpha(int taille_alpha) {
    // borne la taille de l’alphabet entre 1 et la taille maximale disponible
    int max_alpha = (int)strlen(alphabet_base);
    if (taille_alpha < 1) {
        return 1;
    }
    if (taille_alpha > max_alpha) {
        return max_alpha;
    }
    return taille_alpha;
}

void generer_texte(long longueur, int taille_alpha, FILE *out) {
    // génère un texte pseudo-aléatoire de "longueur" caractères
    // le texte est écrit directement dans out (stdout dans le sujet)
    if (!out || longueur <= 0) {
        return;
    }

    // ajuste la taille d’alphabet pour éviter un accès hors limites
    taille_alpha = clamp_alpha(taille_alpha);

    // génère caractère par caractère
    for (long i = 0; i < longueur; ++i) {
        // choisit un symbole parmi les taille_alpha premiers de alphabet_base
        char c = alphabet_base[rand() % taille_alpha];
        fputc(c, out);
    }
}

void generer_mots(int nb_mots, int min_len, int max_len, int taille_alpha, FILE *out) {
    // génère nb_mots mots, un mot par ligne
    // chaque mot a une longueur tirée uniformément entre min_len et max_len
    if (!out || nb_mots <= 0 || min_len <= 0 || max_len < min_len) {
        return;
    }

    // ajuste la taille d’alphabet pour rester dans alphabet_base
    taille_alpha = clamp_alpha(taille_alpha);

    // taille de l’intervalle des longueurs possibles
    int range = max_len - min_len + 1;

    // boucle sur le nombre de mots à produire
    for (int i = 0; i < nb_mots; ++i) {
        // tirage de la longueur du mot i
        int len = min_len + rand() % range;

        // génère le mot caractère par caractère
        for (int j = 0; j < len; ++j) {
            char c = alphabet_base[rand() % taille_alpha];
            fputc(c, out);
        }

        // fin de mot (un mot par ligne)
        fputc('\n', out);
    }
}
