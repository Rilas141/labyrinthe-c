#include "generator.h"

#include <stdlib.h>

/* ------------------------------------------------------------------ */
/* Union-Find (ensembles disjoints)                                    */
/* ------------------------------------------------------------------ */

/* Chaque salle appartient a un ensemble. Un ensemble est un arbre :
   parent[i] est la case au-dessus de i, et la racine est la case qui est
   son propre parent. Deux salles sont deja reliees si elles ont la meme
   racine. */
static size_t uf_trouver(const size_t *parent, size_t i)
{
    /* On remonte de parent en parent jusqu'a la racine. */
    while (parent[i] != i) {
        i = parent[i];
    }
    return i;
}

/* Fusionne les ensembles de a et b.
   Renvoie false s'ils etaient deja dans le meme ensemble. */
static bool uf_unir(size_t *parent, size_t a, size_t b)
{
    size_t racine_a = uf_trouver(parent, a);
    size_t racine_b = uf_trouver(parent, b);
    if (racine_a == racine_b) {
        return false;
    }
    parent[racine_a] = racine_b;
    return true;
}

/* ------------------------------------------------------------------ */
/* Murs entre deux salles                                              */
/* ------------------------------------------------------------------ */

/* Un mur "cassable" : la case du mur, les deux salles qu'il separe,
   et s'il est sur une frontiere entre deux zones. */
typedef struct {
    size_t mur;
    size_t salle_a;
    size_t salle_b;
    bool frontiere;
} Mur;

/* Melange de Fisher-Yates : on part de la fin du tableau et on echange
   chaque mur avec un mur tire au hasard avant lui (ou avec lui-meme).
   Chaque ordre a la meme probabilite. */
static void melanger(Mur *murs, size_t nombre)
{
    if (nombre < 2) {
        return;
    }
    for (size_t i = nombre - 1; i > 0; --i) {
        size_t j = rand() % (i + 1);
        Mur tmp = murs[i];
        murs[i] = murs[j];
        murs[j] = tmp;
    }
}

/* Numero de la zone qui contient la case (x, y). */
static size_t numero_zone(const Maze *maze, size_t x, size_t y,
                          size_t zones_x, size_t zones_y)
{
    size_t zx = x * zones_x / maze->width;
    size_t zy = y * zones_y / maze->height;
    return zy * zones_x + zx;
}

/* Plus grande coordonnee impaire <= limite (limite >= 1). */
static size_t dernier_impair(size_t limite)
{
    return (limite % 2 == 1) ? limite : limite - 1;
}

bool generator_zones(Maze *maze, unsigned graine,
                     size_t zones_x, size_t zones_y,
                     unsigned char *sorties)
{
    if (maze == NULL || maze->cells == NULL ||
        maze->width < 3 || maze->height < 3 ||
        zones_x == 0 || zones_y == 0) {
        return false;
    }

    size_t largeur = maze->width;
    size_t hauteur = maze->height;
    size_t n = largeur * hauteur;

    /* Au plus 2 murs par salle (droite et bas), donc moins de n murs. */
    size_t *parent = (size_t *)malloc(n * sizeof(size_t));
    Mur *murs = (Mur *)malloc(n * sizeof(Mur));
    if (parent == NULL || murs == NULL) {
        free(parent);
        free(murs);
        return false;
    }

    srand(graine);

    /* 1) Tout devient mur, puis on creuse les salles (x et y impairs).
          Chaque salle est seule dans son ensemble au depart. */
    for (size_t i = 0; i < n; ++i) {
        maze->cells[i].type = CELL_WALL;
        parent[i] = i;
        if (sorties != NULL) {
            sorties[i] = 0;
        }
    }
    for (size_t y = 1; y < hauteur - 1; y += 2) {
        for (size_t x = 1; x < largeur - 1; x += 2) {
            maze->cells[y * largeur + x].type = CELL_EMPTY;
        }
    }

    /* 2) Liste des murs qui separent deux salles voisines.
          Un mur est sur une frontiere si ses deux salles sont dans
          des zones differentes. */
    size_t nb_murs = 0;
    for (size_t y = 1; y < hauteur - 1; y += 2) {
        for (size_t x = 1; x < largeur - 1; x += 2) {
            size_t salle = y * largeur + x;
            size_t zone = numero_zone(maze, x, y, zones_x, zones_y);
            if (x + 2 < largeur - 1) {          /* salle a droite */
                murs[nb_murs].mur = salle + 1;
                murs[nb_murs].salle_a = salle;
                murs[nb_murs].salle_b = salle + 2;
                murs[nb_murs].frontiere =
                    numero_zone(maze, x + 2, y, zones_x, zones_y) != zone;
                nb_murs++;
            }
            if (y + 2 < hauteur - 1) {          /* salle en dessous */
                murs[nb_murs].mur = salle + largeur;
                murs[nb_murs].salle_a = salle;
                murs[nb_murs].salle_b = salle + 2 * largeur;
                murs[nb_murs].frontiere =
                    numero_zone(maze, x, y + 2, zones_x, zones_y) != zone;
                nb_murs++;
            }
        }
    }
    melanger(murs, nb_murs);

    /* 3) Kruskal, premiere boucle : les murs a l'interieur des zones.
          On casse un mur seulement si ses deux salles ne sont pas encore
          reliees : on ne cree jamais de boucle. A la fin de cette boucle,
          chaque zone est un petit labyrinthe a elle toute seule. */
    for (size_t i = 0; i < nb_murs; ++i) {
        if (!murs[i].frontiere) {
            if (uf_unir(parent, murs[i].salle_a, murs[i].salle_b)) {
                maze->cells[murs[i].mur].type = CELL_EMPTY;
            }
        }
    }

    /* 4) Deuxieme boucle : les murs de frontiere entre deux zones.
          Meme regle, donc on n'ouvre que les murs necessaires pour relier
          toutes les zones : ce sont les points de sortie.
          Avec une seule zone, il n'y a aucun mur de frontiere. */
    for (size_t i = 0; i < nb_murs; ++i) {
        if (murs[i].frontiere) {
            if (uf_unir(parent, murs[i].salle_a, murs[i].salle_b)) {
                maze->cells[murs[i].mur].type = CELL_EMPTY;
                if (sorties != NULL) {
                    sorties[murs[i].mur] = GENERATOR_SORTIE;
                }
            }
        }
    }

    free(parent);
    free(murs);

    /* 5) Depart dans la premiere salle, arrivee dans la derniere. */
    size_t fin_x = dernier_impair(largeur - 2);
    size_t fin_y = dernier_impair(hauteur - 2);
    maze_set_cell(maze, 1, 1, CELL_START);
    if (fin_x != 1 || fin_y != 1) {
        maze_set_cell(maze, fin_x, fin_y, CELL_EXIT);
    }
    return true;
}

bool generator_kruskal(Maze *maze, unsigned graine)
{
    /* Une seule zone = Kruskal classique sur toute la grille. */
    return generator_zones(maze, graine, 1, 1, NULL);
}
