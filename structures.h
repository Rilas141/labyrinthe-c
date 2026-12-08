#ifndef STRUCTURES_H
#define STRUCTURES_H

/* Structures de données génériques : pile, file et tas.
   Elles ne connaissent pas le type de leurs éléments, seulement leur
   taille en octets (taille_element). Un élément est copié avec memcpy.
   Même principe que l'ArrayList de l'exercice 142 du CC2. */

#include <stdbool.h>
#include <stddef.h>

/* ---------- Pile (dernier entré, premier sorti) : utilisée par DFS ---------- */
typedef struct {
    void *donnees;          /* bloc de capacite * taille_element octets */
    size_t taille_element;  /* sizeof d'un élément */
    size_t nombre;          /* éléments présents (le sommet est donnees[nombre - 1]) */
    size_t capacite;        /* places réservées */
} Pile;

/* Crée une pile vide (NULL si échec). */
Pile *pile_creer(size_t taille_element);

/* Copie l'élément pointé au sommet. Renvoie false si l'allocation échoue. */
bool pile_empiler(Pile *pile, const void *element);

/* Copie le sommet dans *sortie puis le retire. Renvoie false si la pile est vide. */
bool pile_depiler(Pile *pile, void *sortie);

bool pile_vide(const Pile *pile);

/* Libère la pile et met *pile à NULL. */
void pile_liberer(Pile **pile);

/* ---------- File (premier entré, premier sorti) : utilisée par BFS ---------- */
typedef struct {
    void *donnees;          /* bloc de capacite * taille_element octets */
    size_t taille_element;
    size_t tete;            /* indice du prochain élément à sortir */
    size_t queue;           /* indice de la prochaine case libre */
    size_t capacite;
} File;

File *file_creer(size_t taille_element);
bool file_enfiler(File *file, const void *element);
bool file_defiler(File *file, void *sortie);
bool file_vide(const File *file);
void file_liberer(File **file);

/* ---------- Tas minimum (file de priorité) : utilisé par A* ---------- */
/* comparer(a, b) renvoie un nombre < 0 si a doit sortir avant b,
   0 si égalité, > 0 sinon (même convention que strcmp et qsort). */
typedef struct {
    void *donnees;
    size_t taille_element;
    size_t nombre;
    size_t capacite;
    int (*comparer)(const void *a, const void *b);
} Tas;

Tas *tas_creer(size_t taille_element, int (*comparer)(const void *a, const void *b));

/* Ajoute une copie de l'élément, puis le fait remonter à sa place. */
bool tas_inserer(Tas *tas, const void *element);

/* Copie le plus petit élément dans *sortie et le retire. false si le tas est vide. */
bool tas_extraire(Tas *tas, void *sortie);

bool tas_vide(const Tas *tas);
void tas_liberer(Tas **tas);

#endif
