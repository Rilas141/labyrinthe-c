/* Structures génériques : pile, file, tas.
   Squelette : chaque fonction contient les étapes à coder.
   Notions : void *, taille des éléments, memcpy, realloc, pointeurs de
   fonctions (comparer du tas). Modèle : ArrayList_ajouter de l'exercice 142. */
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
    /* 1. Si nombre < *capacite : rien à faire, renvoyer true.
       2. Nouvelle capacité : *capacite * 2 + 16.
       3. realloc de *donnees vers (nouvelle capacité * t) octets, dans un
          pointeur TEMPORAIRE ; si NULL, renvoyer false.
       4. Mettre à jour *donnees et *capacite, renvoyer true. */
    if (nombre < *capacite) {
        return true;
    }
    size_t nouvelle_capacite = *capacite * 2 + 16;
    void *nouveau_bloc = realloc(*donnees, nouvelle_capacite * t);
    if (nouveau_bloc == NULL) {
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
    /* malloc de la structure ; donnees = NULL ; taille_element ; nombre = capacite = 0. */
    Pile *pile = malloc(sizeof(Pile));
    if (pile == NULL) {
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
    /* 1. agrandir(&pile->donnees, &pile->capacite, pile->nombre, pile->taille_element).
    2. memcpy de l'élément vers adresse(donnees, nombre, taille_element).
    3. nombre++. */
    if (!agrandir(&pile->donnees, &pile->capacite, pile->nombre, pile->taille_element)) {
        return false;
    }
    memcpy(adresse(pile->donnees, pile->nombre, pile->taille_element), element, pile->taille_element);
    pile->nombre++;
    return true;
}

bool pile_depiler(Pile *pile, void *sortie)
{
    /* 1. Pile vide : renvoyer false.
       2. nombre-- (le sommet est maintenant à l'indice nombre).
       3. memcpy du sommet vers sortie. */
    if (pile->nombre == 0) {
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
    /* Si pile et *pile ne sont pas NULL : free des données, free de la
       structure, *pile = NULL (comme ArrayList_liberer). */
    if (pile != NULL && *pile != NULL) {
        free((*pile)->donnees);
        free(*pile);
        *pile = NULL;
    }
}

/* ===================================================================== */
/*                                 FILE                                  */
/* ===================================================================== */
/* Même idée que la file de ton BFS : on écrit à l'indice queue et on lit
   à l'indice tete. Les cases déjà lues ne sont pas réutilisées (simple,
   et suffisant ici : chaque case du labyrinthe n'entre qu'une fois). */

File *file_creer(size_t taille_element)
{
    /* Comme pile_creer, avec tete = queue = capacite = 0. */
    File *file = malloc(sizeof(File));
    if (file == NULL) {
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
    /* agrandir(... file->queue ...), memcpy à l'indice queue, queue++. */
    if (!agrandir(&file->donnees, &file->capacite, file->queue, file->taille_element)) {
        return false;
    }
    memcpy(adresse(file->donnees, file->queue, file->taille_element), element, file->taille_element);
    file->queue++;
    return true;
}

bool file_defiler(File *file, void *sortie)
{
    /* Vide si tete == queue. Sinon memcpy depuis l'indice tete, tete++. */
    if (file->tete == file->queue) {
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
    if (file != NULL && *file != NULL) {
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
    for (size_t k = 0; k < tas->taille_element; k++) {
        unsigned char tmp = a[k];
        a[k] = b[k];
        b[k] = tmp;
    }
}

Tas *tas_creer(size_t taille_element, int (*comparer)(const void *a, const void *b))
{
    /* Comme pile_creer, et on range la fonction comparer dans la structure. */
    Tas *tas = malloc(sizeof(Tas));
    if (tas == NULL) return NULL;
    tas->donnees = NULL;
    tas->capacite = 0;
    tas->taille_element = taille_element;
    tas->nombre = 0;
    tas->comparer = comparer;
    return tas;
}

bool tas_inserer(Tas *tas, const void *element)
{
    /* 1. agrandir, puis memcpy de l'élément à la fin (indice nombre), nombre++.
    2. Le faire REMONTER : i = nombre - 1 ;
    tant que i > 0 et que l'élément i est plus petit que son parent (comparer(adresse i, adresse parent) < 0) : echanger(i, parent), i = parent. */
    if (!agrandir(&tas->donnees, &tas->capacite, tas->nombre, tas->taille_element))
        return false;
    memcpy(adresse(tas->donnees, tas->nombre, tas->taille_element), element, tas->taille_element);
    size_t i = tas->nombre;
    tas->nombre++;
    while (i > 0) {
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
    /* 1. Tas vide : false.
    2. memcpy de la racine (indice 0) vers sortie.
    3. nombre-- ; si nombre > 0 : copier le dernier élément (indice nombre)
    à l'indice 0.
    4. Le faire DESCENDRE : i = 0 ; à chaque tour, chercher le plus petit parmi i, son enfant gauche et son enfant droit (s'ils existent, c'est-à-dire si leur indice < nombre). Si c'est i : arrêter.
    Sinon echanger(i, plus_petit) et i = plus_petit. */
    if (tas_vide(tas))
        return false;
    memcpy(sortie, adresse(tas->donnees, 0, tas->taille_element), tas->taille_element);
    tas->nombre--;
    if (tas->nombre > 0)
        memcpy(adresse(tas->donnees, 0, tas->taille_element),
               adresse(tas->donnees, tas->nombre, tas->taille_element),
               tas->taille_element);
    size_t i = 0;
    while (i < tas->nombre) {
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
    if (tas && *tas) {
        free((*tas)->donnees);
        free(*tas);
        *tas = NULL;
    }
}
