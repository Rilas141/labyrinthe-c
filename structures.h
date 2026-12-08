#ifndef STRUCTURES_H
#define STRUCTURES_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    void *donnees;
    size_t taille_element;
    size_t nombre;
    size_t capacite;
} Pile;

Pile *pile_creer(size_t taille_element);

bool pile_empiler(Pile *pile, const void *element);

bool pile_depiler(Pile *pile, void *sortie);

bool pile_vide(const Pile *pile);

void pile_liberer(Pile **pile);

typedef struct {
    void *donnees;
    size_t taille_element;
    size_t tete;
    size_t queue;
    size_t capacite;
} File;

File *file_creer(size_t taille_element);
bool file_enfiler(File *file, const void *element);
bool file_defiler(File *file, void *sortie);
bool file_vide(const File *file);
void file_liberer(File **file);

typedef struct {
    void *donnees;
    size_t taille_element;
    size_t nombre;
    size_t capacite;
    int (*comparer)(const void *a, const void *b);
} Tas;

Tas *tas_creer(size_t taille_element, int (*comparer)(const void *a, const void *b));

bool tas_inserer(Tas *tas, const void *element);

bool tas_extraire(Tas *tas, void *sortie);

bool tas_vide(const Tas *tas);
void tas_liberer(Tas **tas);

#endif
