#include "ac_utils.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALPHABET 256

// structure du trie pour la version matrice de l’automate aho-corasick
typedef struct _trie {
    int maxNode;        // nombre max d’états alloués
    int nextNode;       // prochain état disponible
    int **transition;   // matrice transition[state][caractere]
    int *failure;       // liens de suppléance
    int *output;        // nombre de mots terminant à l’état (après propagation)
} *Trie;

/* =========================
   File (queue) circulaire O(1)
   Enfiler / Defiler
   ========================= */
typedef struct {
    int *data;          // tableau de la file
    int head;           // indice de lecture
    int tail;           // indice d’écriture
    int size;           // taille courante
    int capacity;       // capacité max
} File;

static File *creer_file(int capacity) {
    // crée une file fifo de taille fixe pour le bfs
    if (capacity <= 0) return NULL;

    File *f = (File *)malloc(sizeof(*f));
    if (!f) return NULL;

    f->data = (int *)malloc((size_t)capacity * sizeof(*f->data));
    if (!f->data) {
        free(f);
        return NULL;
    }

    f->head = 0;
    f->tail = 0;
    f->size = 0;
    f->capacity = capacity;
    return f;
}

static void detruire_file(File *f) {
    // libère la mémoire de la file
    if (!f) return;
    free(f->data);
    free(f);
}

static int file_vide(const File *f) {
    // renvoie 1 si la file est vide
    return f->size == 0;
}

static int file_pleine(const File *f) {
    // renvoie 1 si la file est pleine
    return f->size == f->capacity;
}



void Enfiler(File *f, int value) {
    // ajoute un état à la fin de la file (buffer circulaire)
    if (!f) return;
    if (file_pleine(f)) {
        fprintf(stderr, "Erreur: file pleine (overflow).\n");
        exit(1);
    }
    f->data[f->tail] = value;
    f->tail = (f->tail + 1) % f->capacity;
    f->size++;
}


int Defiler(File *f) {
    // retire un état au début de la file
    if (!f) return 0;
    if (file_vide(f)) {
        fprintf(stderr, "Erreur: defiler sur file vide.\n");
        exit(1);
    }
    int value = f->data[f->head];
    f->head = (f->head + 1) % f->capacity;
    f->size--;
    return value;
}

/* =========================
   Matrice de transitions
   ========================= */

static int **alloc_transition_matrix(int maxNode) {
    // alloue la matrice maxNode x ALPHABET, initialisée à -1
    int **mat = (int **)malloc((size_t)maxNode * sizeof(*mat));
    if (!mat) return NULL;

    for (int i = 0; i < maxNode; ++i) {
        mat[i] = (int *)malloc(ALPHABET * sizeof(**mat));
        if (!mat[i]) {
            for (int j = 0; j < i; ++j) free(mat[j]);
            free(mat);
            return NULL;
        }
        // -1 partout : transition absente
        memset(mat[i], 0xFF, ALPHABET * sizeof(**mat));
    }
    return mat;
}

Trie createTrie(int maxNode) {
    // crée un trie dimensionné pour maxNode états
    if (maxNode <= 0) return NULL;

    Trie t = (Trie)malloc(sizeof(*t));
    if (!t) return NULL;

    t->maxNode = maxNode;
    t->nextNode = 1; // 0 = racine
    t->transition = alloc_transition_matrix(maxNode);
    if (!t->transition) {
        free(t);
        return NULL;
    }

    t->failure = (int *)malloc((size_t)maxNode * sizeof(*t->failure));
    t->output  = (int *)malloc((size_t)maxNode * sizeof(*t->output));
    if (!t->failure || !t->output) {
        free(t->failure);
        free(t->output);
        for (int i = 0; i < maxNode; ++i) free(t->transition[i]);
        free(t->transition);
        free(t);
        return NULL;
    }

    // initialise failure et output à 0
    memset(t->failure, 0, (size_t)maxNode * sizeof(*t->failure));
    memset(t->output,  0, (size_t)maxNode * sizeof(*t->output));
    return t;
}

void insertInTrie(Trie t, const unsigned char *w) {
    // insère un mot : suit les arcs existants puis crée les nouveaux états
    if (!t || !w) return;

    int state = 0;
    const unsigned char *p = w;

    while (*p) {
        int next = t->transition[state][*p];
        if (next == -1) break;
        state = next;
        ++p;
    }

    for (; *p; ++p) {
        if (t->nextNode >= t->maxNode) return;
        int next = t->nextNode++;
        t->transition[state][*p] = next;
        state = next;
    }

    // marque fin de mot
    t->output[state] += 1;
}

void destroyTrie(Trie t) {
    // libère la mémoire du trie
    if (!t) return;
    for (int i = 0; i < t->maxNode; ++i) free(t->transition[i]);
    free(t->transition);
    free(t->failure);
    free(t->output);
    free(t);
}

static void build_failure(Trie t) {
    // calcule les liens failure avec un bfs et complète l’automate
    File *queue = creer_file(t->maxNode + 1);
    if (!queue) {
        fprintf(stderr, "Erreur: impossible de creer la file.\n");
        exit(1);
    }

    t->failure[0] = 0;

    // initialisation : depuis la racine, si pas d’arc alors transition vers 0
    for (int c = 0; c < ALPHABET; ++c) {
        int s = t->transition[0][c];
        if (s != -1) {
            t->failure[s] = 0;
            Enfiler(queue, s);
        } else {
            t->transition[0][c] = 0;
        }
    }

    while (!file_vide(queue)) {
        int r = Defiler(queue);

        for (int c = 0; c < ALPHABET; ++c) {
            int s = t->transition[r][c];
            if (s != -1) {
                // cas où la transition existe : calcule failure[s] et propage output
                Enfiler(queue, s);
                t->failure[s] = t->transition[t->failure[r]][c];
                t->output[s] += t->output[t->failure[s]];
            } else {
                // sinon, on complète avec la transition de l’état failure
                t->transition[r][c] = t->transition[t->failure[r]][c];
            }
        }
    }

    detruire_file(queue);
}

static long long ac_count(Trie t, const unsigned char *text, size_t len) {
    // parcours du texte : transitions en O(1) grâce à la matrice complétée
    int state = 0;
    long long count = 0;

    for (size_t i = 0; i < len; ++i) {
        unsigned char c = text[i];
        state = t->transition[state][c];
        count += t->output[state];
    }
    return count;
}

int main(int argc, char **argv) {
    // attend exactement deux fichiers : mots puis texte
    if (argc != 3) {
        fprintf(stderr, "Usage: %s mots.txt texte.txt\n", argv[0]);
        return 1;
    }

    // charge les mots (un mot par ligne)
    WordList words;
    if (!load_words(argv[1], &words)) return 1;

    if (words.count == 0) {
        free_words(&words);
        fprintf(stderr, "Aucun mot a inserer.\n");
        return 1;
    }

    // taille max du trie = somme des longueurs + racine
    if (words.total_len + 1 > (size_t)INT_MAX) {
        free_words(&words);
        fprintf(stderr, "Taille de trie trop grande.\n");
        return 1;
    }

    Trie trie = createTrie((int)(words.total_len + 1));
    if (!trie) {
        free_words(&words);
        fprintf(stderr, "Erreur creation trie.\n");
        return 1;
    }

    // construit le trie en insérant tous les mots
    for (int i = 0; i < words.count; ++i) {
        insertInTrie(trie, (const unsigned char *)words.words[i]);
    }

    // calcule les suppléants et complète l’automate
    build_failure(trie);

    // lit le texte complet en mémoire
    size_t text_len = 0;
    unsigned char *text = read_text(argv[2], &text_len);
    if (!text) {
        destroyTrie(trie);
        free_words(&words);
        return 1;
    }

    // calcule le nombre total d’occurrences exactes
    long long total = ac_count(trie, text, text_len);
    printf("%lld\n", total);

    free(text);
    destroyTrie(trie);
    free_words(&words);
    return 0;
}
