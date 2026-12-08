/* Recherche en profondeur (DFS) avec la pile générique.
   Squelette : chaque fonction contient les étapes à coder.

   Différence avec BFS : BFS range les cases à visiter dans une FILE (la plus
   ancienne sort d'abord : on avance par distance croissante, le chemin trouvé
   est le plus court). DFS les range dans une PILE (la plus récente sort
   d'abord : on s'enfonce dans un couloir jusqu'au bout avant de revenir).
   DFS trouve un chemin s'il en existe un, mais pas forcément le plus court. */
#include "solver.h"
#include "structures.h"

#include <stdlib.h>

bool solver_construire_chemin(const size_t *parent, size_t depart, size_t arrivee,
                              SolverResult *result)
{
   size_t longueur_chemin = 0;
   for (size_t p = arrivee; p != depart; p = parent[p])
   {
       longueur_chemin++;
   }
   longueur_chemin++;

   result->path = (size_t *)malloc(longueur_chemin * sizeof(size_t));
   if (!result->path)
   {
       return false;
   }

   result->path_length = longueur_chemin;
   size_t courant = arrivee;
   for (size_t i = longueur_chemin; i > 0; i--)
   {
       result->path[i - 1] = courant;
       courant = parent[courant];
   }

   return true;
}

bool solver_dfs(const Maze *maze, SolverResult *result)
{
   size_t depart, arrivee, courant;
   size_t voisins[4];
   size_t compteur_voisins;

   result->explored = NULL;
   result->explored_count = 0;
   result->path = NULL;
   result->path_length = 0;

   if (!trouver_depart_arrivee(maze, &depart, &arrivee))
       return false;

   size_t n = maze->width * maze->height;
   bool *visite = (bool *)calloc(n, sizeof(bool));
   size_t *parent = (size_t *)calloc(n, sizeof(size_t));
   result->explored = (size_t *)calloc(n, sizeof(size_t));
   Pile *pile = pile_creer(sizeof(size_t));
   if (!visite || !parent || !result->explored || !pile)
   {
       free(visite);
       free(parent);
       pile_liberer(&pile);
       solver_result_free(result);
       return false;
   }
   pile_empiler(pile, &depart);
   while (pile_depiler(pile, &courant))
   {
       if (visite[courant])
           continue;
       visite[courant] = true;
       result->explored[result->explored_count++] = courant;
       if (courant == arrivee)
           break;
       compteur_voisins = maze_neighbors(maze,courant % maze->width, courant / maze->width, voisins);
       for (size_t i = 0; i < compteur_voisins; i++)
       {
           size_t voisin = voisins[i];
           if (!visite[voisin])
           {
               parent[voisin] = courant;
               pile_empiler(pile, &voisin);
           }
       }
   }
   if (visite[arrivee] && !solver_construire_chemin(parent, depart, arrivee, result))
   {
       free(visite);
       free(parent);
       pile_liberer(&pile);
       solver_result_free(result);
       return false;
   }
   free(visite);
   free(parent);
   pile_liberer(&pile);
   return true;
}
