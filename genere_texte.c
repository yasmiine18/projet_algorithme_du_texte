#include "generateur.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <time.h>

static int parse_long(const char *arg, long *out) {
    // convertit un argument en long et vérifie qu’il est bien valide
    char *end = NULL;
    errno = 0;
    long val = strtol(arg, &end, 10);
    if (errno != 0 || end == arg || *end != '\0') {
        return 0;
    }
    *out = val;
    return 1;
}

int main(int argc, char **argv) {
    // programme conforme au sujet : 2 paramètres obligatoires
    if (argc != 3) {
        fprintf(stderr, "Usage: %s longueur tailleAlphabet\n", argv[0]);
        return 1;
    }

    long longueur = 0;
    long alpha_long = 0;

    // parse et validation des arguments
    if (!parse_long(argv[1], &longueur) || !parse_long(argv[2], &alpha_long)) {
        fprintf(stderr, "Arguments invalides.\n");
        return 1;
    }

    // vérifie les contraintes (valeurs positives et alphabet raisonnable)
    if (longueur <= 0 || alpha_long <= 0 || alpha_long > INT_MAX) {
        fprintf(stderr, "Arguments hors limites.\n");
        return 1;
    }

    // initialisation du générateur pseudo-aléatoire
    srand((unsigned int)time(NULL));

    // génère le texte sur stdout
    generer_texte(longueur, (int)alpha_long, stdout);

    // ajoute un retour à la ligne à la fin (pratique pour les fichiers texte)
    fputc('\n', stdout); /* <- recommandé */
    return 0;
}
