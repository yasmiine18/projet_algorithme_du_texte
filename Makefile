CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2

all: genere-texte genere-mots ac-matrice ac-hachage

genere-texte: genere_texte.o generateur.o
	$(CC) $(CFLAGS) -o $@ $^

genere-mots: genere_mots.o generateur.o
	$(CC) $(CFLAGS) -o $@ $^

ac-matrice: ac_matrice.o ac_utils.o
	$(CC) $(CFLAGS) -o $@ $^

ac-hachage: ac_hachage.o ac_utils.o
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o genere-texte genere-mots ac-matrice ac-hachage
