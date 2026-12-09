#ifndef GENERATOR_H
#define GENERATOR_H

#include "maze.h"

/* Valeur ecrite dans le tableau "sorties" pour marquer un point de sortie. */
#define GENERATOR_SORTIE 1

/* Genere un labyrinthe parfait avec l'algorithme de Kruskal (Union-Find).
   "Parfait" : un seul chemin entre deux cases, aucune zone fermee.
   Les cases (x impair, y impair) sont les salles, le reste commence en mur.
   Place ensuite le depart S en haut a gauche et l'arrivee E en bas a droite.
   La grille doit faire au moins 3 x 3. Renvoie false en cas d'erreur. */
bool generator_kruskal(Maze *maze, unsigned graine);

/* Meme algorithme, mais la grille est d'abord decoupee en
   zones_x * zones_y zones rectangulaires :
   1) on genere un labyrinthe independant dans chaque zone ;
   2) on relie les zones entre elles en ouvrant quelques murs de frontiere,
      les "points de sortie".
   Si "sorties" n'est pas NULL (tableau de width * height cases),
   les points de sortie y sont marques avec GENERATOR_SORTIE. */
bool generator_zones(Maze *maze, unsigned graine,
                     size_t zones_x, size_t zones_y,
                     unsigned char *sorties);

#endif
