/* Structures de données génériques : pile, file et tas.
   Elles ne connaissent pas le type de leurs éléments, seulement leur
   taille en octets : un élément est copié octet par octet avec memcpy. */
#include "structures.h"

#include <stdlib.h>
#include <string.h>

/* Adresse de l'élément d'indice i dans un bloc d'éléments de taille t.
   On passe par unsigned char * car on ne peut pas faire de calcul sur un void *. */
static void *adresse(void *donnees, size_t i, size_t t)
{
    return (unsigned char *)donnees + i * t;
}

/* Agrandit un bloc pour qu'il contienne au moins nombre + 1 éléments.
   Renvoie false si realloc échoue (le bloc d'origine reste alors valide). */
static bool agrandir(void **donnees, size_t *capacite, size_t nombre, size_t t)
{
    if (nombre < *capacite)
    {
        return true;
    }
    size_t nouvelle_capacite = *capacite * 2 + 16;
    void *nouveau_bloc = realloc(*donnees, nouvelle_capacite * t);
    if (nouveau_bloc == NULL)
    {
        return false;
    }
    *donnees = nouveau_bloc;
    *capacite = nouvelle_capacite;
    return true;
}

/* ===================================================================== */
/*                                 PILE                                  */
/* ===================================================================== */

Pile *pile_creer(size_t taille_element)
{
    Pile *pile = malloc(sizeof(Pile));
    if (pile == NULL)
    {
        return NULL;
    }
    pile->donnees = NULL;
    pile->taille_element = taille_element;
    pile->nombre = 0;
    pile->capacite = 0;
    return pile;
}

bool pile_empiler(Pile *pile, const void *element)
{
    if (!agrandir(&pile->donnees, &pile->capacite, pile->nombre, pile->taille_element))
    {
        return false;
    }
    memcpy(adresse(pile->donnees, pile->nombre, pile->taille_element), element, pile->taille_element);
    pile->nombre++;
    return true;
}

bool pile_depiler(Pile *pile, void *sortie)
{
    if (pile->nombre == 0)
    {
        return false;
    }
    pile->nombre--;
    memcpy(sortie, adresse(pile->donnees, pile->nombre, pile->taille_element), pile->taille_element);
    return true;
}

bool pile_vide(const Pile *pile)
{
    return pile->nombre == 0;
}

void pile_liberer(Pile **pile)
{
    if (pile != NULL && *pile != NULL)
    {
        free((*pile)->donnees);
        free(*pile);
        *pile = NULL;
    }
}

/* ===================================================================== */
/*                                 FILE                                  */
/* ===================================================================== */
/* Comme la file du BFS de solver.c : on écrit à l'indice queue et on lit
   à l'indice tete. Les cases déjà lues ne sont pas réutilisées (simple,
   et suffisant ici : chaque case du labyrinthe n'entre qu'une fois). */

File *file_creer(size_t taille_element)
{
    File *file = malloc(sizeof(File));
    if (file == NULL)
    {
        return NULL;
    }
    file->donnees = NULL;
    file->taille_element = taille_element;
    file->capacite = 0;
    file->tete = 0;
    file->queue = 0;
    return file;
}

bool file_enfiler(File *file, const void *element)
{
    if (!agrandir(&file->donnees, &file->capacite, file->queue, file->taille_element))
    {
        return false;
    }
    memcpy(adresse(file->donnees, file->queue, file->taille_element), element, file->taille_element);
    file->queue++;
    return true;
}

bool file_defiler(File *file, void *sortie)
{
    if (file->tete == file->queue)
    {
        return false;
    }
    memcpy(sortie, adresse(file->donnees, file->tete, file->taille_element), file->taille_element);
    file->tete++;
    return true;
}

bool file_vide(const File *file)
{
    return file->tete == file->queue;
}

void file_liberer(File **file)
{
    if (file != NULL && *file != NULL)
    {
        free((*file)->donnees);
        free(*file);
        *file = NULL;
    }
}

/* ===================================================================== */
/*                                  TAS                                  */
/* ===================================================================== */
/* Tas minimum rangé dans un tableau : pour la case i,
   parent = (i - 1) / 2, enfant gauche = 2 * i + 1, enfant droit = 2 * i + 2.
   La règle : chaque parent est <= à ses enfants (selon comparer),
   donc le plus petit élément est toujours à l'indice 0. */

/* Échange les éléments i et j, octet par octet (aucune allocation). */
static void echanger(Tas *tas, size_t i, size_t j)
{
    unsigned char *a = adresse(tas->donnees, i, tas->taille_element);
    unsigned char *b = adresse(tas->donnees, j, tas->taille_element);
    for (size_t k = 0; k < tas->taille_element; k++)
    {
        unsigned char tmp = a[k];
        a[k] = b[k];
        b[k] = tmp;
    }
}

Tas *tas_creer(size_t taille_element, int (*comparer)(const void *a, const void *b))
{
    Tas *tas = malloc(sizeof(Tas));
    if (tas == NULL)
        return NULL;
    tas->donnees = NULL;
    tas->capacite = 0;
    tas->taille_element = taille_element;
    tas->nombre = 0;
    tas->comparer = comparer;
    return tas;
}

bool tas_inserer(Tas *tas, const void *element)
{
    if (!agrandir(&tas->donnees, &tas->capacite, tas->nombre, tas->taille_element))
        return false;
    memcpy(adresse(tas->donnees, tas->nombre, tas->taille_element), element, tas->taille_element);
    size_t i = tas->nombre;
    tas->nombre++;
    while (i > 0)
    {
        size_t parent = (i - 1) / 2;
        if (tas->comparer(adresse(tas->donnees, i, tas->taille_element),
                          adresse(tas->donnees, parent, tas->taille_element)) >= 0)
            break;
        echanger(tas, i, parent);
        i = parent;
    }
    return true;
}

bool tas_extraire(Tas *tas, void *sortie)
{
    if (tas_vide(tas))
        return false;
    memcpy(sortie, adresse(tas->donnees, 0, tas->taille_element), tas->taille_element);
    tas->nombre--;
    if (tas->nombre > 0)
        memcpy(adresse(tas->donnees, 0, tas->taille_element),
               adresse(tas->donnees, tas->nombre, tas->taille_element),
               tas->taille_element);
    size_t i = 0;
    while (i < tas->nombre)
    {
        size_t gauche = 2 * i + 1;
        size_t droite = 2 * i + 2;
        size_t plus_petit = i;
        if (gauche < tas->nombre &&
            tas->comparer(adresse(tas->donnees, gauche, tas->taille_element),
                          adresse(tas->donnees, plus_petit, tas->taille_element)) < 0)
            plus_petit = gauche;
        if (droite < tas->nombre &&
            tas->comparer(adresse(tas->donnees, droite, tas->taille_element),
                          adresse(tas->donnees, plus_petit, tas->taille_element)) < 0)
            plus_petit = droite;
        if (plus_petit == i)
            break;
        echanger(tas, i, plus_petit);
        i = plus_petit;
    }
    return true;
}

bool tas_vide(const Tas *tas)
{
    return tas == NULL || tas->nombre == 0;
}

void tas_liberer(Tas **tas)
{
    if (tas && *tas)
    {
        free((*tas)->donnees);
        free(*tas);
        *tas = NULL;
    }
}
