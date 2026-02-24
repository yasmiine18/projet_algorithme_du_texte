#ifndef AC_UTILS_H
#define AC_UTILS_H

#include <stddef.h>

// structure simple pour stocker la liste des mots lus depuis un fichier
// words : tableau de chaînes (un mot par ligne)
// count : nombre total de mots
// total_len : somme des longueurs des mots (utile pour dimensionner le trie)
typedef struct {
    char **words;
    int count;
    size_t total_len;
} WordList;

// charge les mots depuis un fichier (un mot par ligne)
int load_words(const char *path, WordList *out);

// libère la mémoire associée à une WordList
void free_words(WordList *list);

// lit un fichier texte complet en mémoire
// renvoie un buffer alloué dynamiquement (à free), et met la longueur dans len_out
unsigned char *read_text(const char *path, size_t *len_out);

#endif
