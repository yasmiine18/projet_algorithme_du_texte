#include "ac_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup_string(const char *src) {
    // duplique une chaîne (équivalent simple de strdup, mais portable)
    size_t len = strlen(src);
    char *dst = (char *)malloc(len + 1);
    if (!dst) {
        return NULL;
    }
    memcpy(dst, src, len + 1);
    return dst;
}

int load_words(const char *path, WordList *out) {
    // charge un fichier de mots : un mot par ligne
    // remplit out->words (tableau de chaînes), out->count (nb mots)
    // et out->total_len (somme des longueurs, utile pour dimensionner le trie)
    FILE *f = fopen(path, "r");
    if (!f) {
        perror("Erreur ouverture mots");
        return 0;
    }

    // initialisation de la structure de sortie
    out->words = NULL;
    out->count = 0;
    out->total_len = 0;

    int capacity = 0;
    char buffer[4096];

    // lecture ligne par ligne
    while (fgets(buffer, sizeof(buffer), f)) {
        // supprime le \n / \r\n de fin de ligne
        size_t len = strcspn(buffer, "\r\n");
        buffer[len] = '\0';

        // ignore les lignes vides
        if (len == 0) {
            continue;
        }

        // agrandit dynamiquement le tableau out->words si besoin
        if (out->count == capacity) {
            int new_cap = (capacity == 0) ? 16 : capacity * 2;
            char **new_words = (char **)realloc(out->words, (size_t)new_cap * sizeof(*new_words));
            if (!new_words) {
                // en cas d’échec, on nettoie tout ce qui a été alloué
                fclose(f);
                free_words(out);
                return 0;
            }
            out->words = new_words;
            capacity = new_cap;
        }

        // copie la ligne pour la stocker dans out->words
        char *word = dup_string(buffer);
        if (!word) {
            fclose(f);
            free_words(out);
            return 0;
        }

        // stocke le mot et met à jour les compteurs
        out->words[out->count++] = word;
        out->total_len += len;
    }

    fclose(f);
    return 1;
}

void free_words(WordList *list) {
    // libère toute la mémoire associée à la liste de mots
    if (!list || !list->words) {
        return;
    }
    for (int i = 0; i < list->count; ++i) {
        free(list->words[i]);
    }
    free(list->words);

    // remet la structure dans un état propre
    list->words = NULL;
    list->count = 0;
    list->total_len = 0;
}

unsigned char *read_text(const char *path, size_t *len_out) {
    // lit un fichier texte en mémoire et renvoie un buffer
    // len_out reçoit la longueur finale (sans \n et \r)
    FILE *f = fopen(path, "rb");
    if (!f) {
        perror("Erreur ouverture texte");
        return NULL;
    }

    // récupère la taille du fichier
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }

    long size = ftell(f);
    if (size < 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);

    // lit le contenu brut du fichier
    unsigned char *raw = (unsigned char *)malloc((size_t)size + 1);
    if (!raw) {
        fclose(f);
        return NULL;
    }

    size_t read = fread(raw, 1, (size_t)size, f);
    fclose(f);
    raw[read] = '\0';

    /* filtrer \n et \r (pratique si le texte finit par un retour ligne) */
    unsigned char *buf = (unsigned char *)malloc(read + 1);
    if (!buf) {
        free(raw);
        return NULL;
    }

    // copie raw vers buf en supprimant les retours à la ligne
    size_t j = 0;
    for (size_t i = 0; i < read; ++i) {
        if (raw[i] != '\n' && raw[i] != '\r') {
            buf[j++] = raw[i];
        }
    }
    buf[j] = '\0';

    free(raw);

    // renvoie la longueur utile (après filtrage)
    if (len_out) {
        *len_out = j;
    }
    return buf;
}
