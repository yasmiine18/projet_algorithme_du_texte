#include "ac_utils.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LOAD_FACTOR 0.75

// edge représente une transition sortante d’un état, utilisée pour parcourir le graphe en bfs
typedef struct _edge {
    unsigned char letter;      // caractère de la transition
    int target;                // état destination
    struct _edge *next;        // transition suivante (liste chaînée)
} Edge;

// hentry représente une entrée de la table de hachage pour une transition (state, letter) -> target
typedef struct _hentry {
    int start;                 // état source
    unsigned char letter;      // caractère lu
    int target;                // état destination
    struct _hentry *next;      // chaînage en cas de collision
} HEntry;

// trie contient les structures nécessaires à l’automate aho-corasick (version hachage)
typedef struct _trie {
    int maxNode;               // nombre maximum de nœuds/états alloués
    int nextNode;              // prochain état disponible (compteur d’états)
    int m;                     // nombre de buckets de la table de hachage
    HEntry **table;            // table de hachage des transitions (clairsemées)
    Edge  **adj;               // liste d’adjacence par état (utile pour bfs)
    int *failure;              // liens de suppléance (failure links)
    int *output;               // nombre de mots finissant à l’état (après propagation)
} *Trie;

// file fifo implémentée en buffer circulaire (pour le bfs)
typedef struct {
    int *data;                 // tableau contenant les éléments de la file
    int head;                  // indice de lecture
    int tail;                  // indice d’écriture
    int size;                  // nombre d’éléments courants
    int capacity;              // capacité maximale du buffer
} File;

static File *creer_file(int capacity) {
    // crée une file de capacité fixée pour le parcours en largeur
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
    // libère la mémoire associée à la file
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
    // ajoute un élément en fin de file (buffer circulaire)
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
    // retire un élément au début de file (buffer circulaire)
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

static int hash_pair(int state, unsigned char letter, int m) {
    // calcule le bucket pour le couple (state, letter)
    unsigned int x = (unsigned int)state;
    return (int)((x * 2654435761u + (unsigned int)letter) % (unsigned int)m);
}

static int findTransition(Trie t, int state, unsigned char letter) {
    // cherche la transition (state, letter) dans la table de hachage
    int h = hash_pair(state, letter, t->m);
    for (HEntry *cur = t->table[h]; cur; cur = cur->next) {
        if (cur->start == state && cur->letter == letter) return cur->target;
    }
    return -1;
}

static void addTransition(Trie t, int state, unsigned char letter, int next) {
    // ajoute une transition dans la table de hachage + dans la liste d’adjacence
    int h = hash_pair(state, letter, t->m);

    HEntry *entry = (HEntry *)malloc(sizeof(*entry));
    if (!entry) {
        fprintf(stderr, "Erreur malloc HEntry.\n");
        exit(1);
    }
    entry->start = state;
    entry->letter = letter;
    entry->target = next;
    entry->next = t->table[h];
    t->table[h] = entry;

    Edge *edge = (Edge *)malloc(sizeof(*edge));
    if (!edge) {
        fprintf(stderr, "Erreur malloc Edge.\n");
        exit(1);
    }
    edge->letter = letter;
    edge->target = next;
    edge->next = t->adj[state];
    t->adj[state] = edge;
}

Trie createTrie(int maxNode) {
    // crée un trie dimensionné pour maxNode états, et dimensionne la table de hachage
    if (maxNode <= 0) return NULL;

    int estimatedTransitions = maxNode * 4;
    int m = (int)(estimatedTransitions / LOAD_FACTOR) + 1;
    if (m < 8) m = 8;

    Trie t = (Trie)malloc(sizeof(*t));
    if (!t) return NULL;

    t->maxNode = maxNode;
    t->nextNode = 1;
    t->m = m;

    t->table   = (HEntry **)calloc((size_t)m, sizeof(*t->table));
    t->adj     = (Edge  **)calloc((size_t)maxNode, sizeof(*t->adj));
    t->failure = (int   *)malloc((size_t)maxNode * sizeof(*t->failure));
    t->output  = (int   *)malloc((size_t)maxNode * sizeof(*t->output));

    if (!t->table || !t->adj || !t->failure || !t->output) {
        free(t->table);
        free(t->adj);
        free(t->failure);
        free(t->output);
        free(t);
        return NULL;
    }

    // initialise failure et output à 0
    memset(t->failure, 0, (size_t)maxNode * sizeof(*t->failure));
    memset(t->output,  0, (size_t)maxNode * sizeof(*t->output));
    return t;
}

void insertInTrie(Trie t, const unsigned char *w) {
    // insère un mot dans le trie : suit les transitions existantes puis crée les manquantes
    if (!t || !w) return;

    int state = 0;
    const unsigned char *p = w;

    while (*p) {
        int next = findTransition(t, state, *p);
        if (next == -1) break;
        state = next;
        ++p;
    }

    for (; *p; ++p) {
        if (t->nextNode >= t->maxNode) return;
        int next = t->nextNode++;
        addTransition(t, state, *p, next);
        state = next;
    }

    // marque la fin de mot : output[state] compte les mots terminant dans cet état
    t->output[state] += 1;
}

void destroyTrie(Trie t) {
    // libère toutes les structures du trie (table de hachage + adjacency + tableaux)
    if (!t) return;

    for (int i = 0; i < t->m; ++i) {
        HEntry *cur = t->table[i];
        while (cur) {
            HEntry *tmp = cur;
            cur = cur->next;
            free(tmp);
        }
    }

    for (int i = 0; i < t->maxNode; ++i) {
        Edge *cur = t->adj[i];
        while (cur) {
            Edge *tmp = cur;
            cur = cur->next;
            free(tmp);
        }
    }

    free(t->table);
    free(t->adj);
    free(t->failure);
    free(t->output);
    free(t);
}

static void build_failure(Trie t) {
    // construit les liens de suppléance (failure links) via un parcours en largeur
    File *queue = creer_file(t->maxNode + 1);
    if (!queue) {
        fprintf(stderr, "Erreur: impossible de creer la file.\n");
        exit(1);
    }

    t->failure[0] = 0;

    // initialisation : tous les fils de la racine ont failure = 0
    for (Edge *e = t->adj[0]; e; e = e->next) {
        t->failure[e->target] = 0;
        Enfiler(queue, e->target);
    }

    while (!file_vide(queue)) {
        int r = Defiler(queue);

        // pour chaque transition sortante de r, on calcule failure du fils
        for (Edge *e = t->adj[r]; e; e = e->next) {
            int s = e->target;
            unsigned char a = e->letter;

            Enfiler(queue, s);

            // on remonte les failure jusqu’à trouver une transition sur a
            int state = t->failure[r];
            int next = findTransition(t, state, a);

            while (next == -1 && state != 0) {
                state = t->failure[state];
                next = findTransition(t, state, a);
            }

            // si aucune transition trouvée, on retombe à la racine
            if (next == -1) next = 0;

            // enregistre failure[s] et propage les sorties
            t->failure[s] = next;
            t->output[s] += t->output[next];
        }
    }

    detruire_file(queue);
}

static long long ac_count(Trie t, const unsigned char *text, size_t len) {
    // parcourt le texte et additionne output[state] pour compter les occurrences totales
    int state = 0;
    long long count = 0;

    for (size_t i = 0; i < len; ++i) {
        unsigned char c = text[i];

        // on tente la transition directe, sinon on remonte les failure
        int next = findTransition(t, state, c);
        while (next == -1 && state != 0) {
            state = t->failure[state];
            next = findTransition(t, state, c);
        }

        // mise à jour de l’état courant
        if (next != -1) state = next;
        else state = 0;

        // output[state] contient le nombre de mots reconnus à cette position
        count += t->output[state];
    }
    return count;
}

int main(int argc, char **argv) {
    // vérifie les arguments (fichier mots, fichier texte)
    if (argc != 3) {
        fprintf(stderr, "Usage: %s mots.txt texte.txt\n", argv[0]);
        return 1;
    }

    // charge la liste de mots à insérer dans le trie
    WordList words;
    if (!load_words(argv[1], &words)) return 1;

    if (words.count == 0) {
        free_words(&words);
        fprintf(stderr, "Aucun mot a inserer.\n");
        return 1;
    }

    // dimensionne le trie avec la somme des longueurs (+1 pour la racine)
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

    // insertion de tous les mots dans le trie
    for (int i = 0; i < words.count; ++i) {
        insertInTrie(trie, (const unsigned char *)words.words[i]);
    }

    // construction des liens failure + propagation output
    build_failure(trie);

    // lecture complète du texte
    size_t text_len = 0;
    unsigned char *text = read_text(argv[2], &text_len);
    if (!text) {
        destroyTrie(trie);
        free_words(&words);
        return 1;
    }

    // comptage total des occurrences exactes
    long long total = ac_count(trie, text, text_len);
    printf("%lld\n", total);

    free(text);
    destroyTrie(trie);
    free_words(&words);
    return 0;
}
