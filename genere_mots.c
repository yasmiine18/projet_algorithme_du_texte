#include "generateur.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <time.h>

static int parse_long(const char *arg, long *out) {
    // convertit un argument en long et vérifie que toute la chaîne est valide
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
    // programme conforme au sujet : 4 paramètres obligatoires
    if (argc != 5) {
        fprintf(stderr, "Usage: %s nbMots minLen maxLen tailleAlphabet\n", argv[0]);
        return 1;
    }

    long nb_mots = 0;
    long min_len = 0;
    long max_len = 0;
    long alpha_long = 0;

    // parse et validation des arguments
    if (!parse_long(argv[1], &nb_mots) ||
        !parse_long(argv[2], &min_len) ||
        !parse_long(argv[3], &max_len) ||
        !parse_long(argv[4], &alpha_long)) {
        fprintf(stderr, "Arguments invalides.\n");
        return 1;
    }

    // vérifie les contraintes (valeurs positives, intervalle correct, alphabet raisonnable)
    if (nb_mots <= 0 || min_len <= 0 || max_len < min_len ||
        alpha_long <= 0 || alpha_long > INT_MAX) {
        fprintf(stderr, "Arguments hors limites.\n");
        return 1;
    }

    // initialisation du générateur pseudo-aléatoire
    srand((unsigned int)time(NULL));

    // génère les mots sur stdout (un mot par ligne)
    generer_mots((int)nb_mots, (int)min_len, (int)max_len, (int)alpha_long, stdout);
    return 0;
}
