/* Recherche A* avec le tas générique.
   Squelette : chaque fonction contient les étapes à coder.

   Idée : comme BFS, mais au lieu de sortir la case la plus ANCIENNE, on sort
   celle qui a le plus petit f = g + h, où :
   - g = nombre de pas depuis S (connu exactement) ;
   - h = estimation du nombre de pas jusqu'à E : la distance de Manhattan
     |x1 - x2| + |y1 - y2| (on ne peut se déplacer qu'en ligne droite,
     donc h ne surestime jamais : A* trouve toujours le plus court chemin).
   A* explore en général BEAUCOUP MOINS de cases que BFS, car il « vise »
   l'arrivée. C'est ce que la comparaison doit montrer. */
#include "solver.h"
#include "structures.h"

#include <stdlib.h>
#include <stdint.h>
/* Ce que l'on range dans le tas : une case et sa priorité f. */
typedef struct
{
   size_t indice;
   size_t f;
} NoeudAStar;

/* Fonction de comparaison donnée au tas (pointeur de fonction). */
static int comparer_noeuds(const void *a, const void *b)
{
   /* Convertir a et b en const NoeudAStar *, puis renvoyer -1, 0 ou 1
      selon leurs champs f. Attention : f est un size_t (non signé),
      ne pas renvoyer a->f - b->f (le résultat ne peut pas être négatif). */
   const NoeudAStar *na = (const NoeudAStar *)a;
   const NoeudAStar *nb = (const NoeudAStar *)b;
   if (na->f < nb->f)
      return -1;
   if (na->f > nb->f)
      return 1;
   return 0;
}

/* Distance de Manhattan entre deux cases données par leurs indices. */
static size_t heuristique(const Maze *maze, size_t i, size_t j)
{
   /* x = indice % largeur, y = indice / largeur pour chaque case.
      Avec des size_t, calculer |a - b| comme (a > b ? a - b : b - a). */
   size_t xi = i % maze->width;
   size_t yi = i / maze->width;
   size_t xj = j % maze->width;
   size_t yj = j / maze->width;
   size_t dx = xi > xj ? xi - xj : xj - xi;
   size_t dy = yi > yj ? yi - yj : yj - yi;
   return dx + dy;
}

bool solver_astar(const Maze *maze, SolverResult *result)
{
   size_t depart, arrivee, courant;
   size_t voisins[4];
   size_t compteur_voisins;
   NoeudAStar noeud;

   result->explored = NULL;
   result->explored_count = 0;
   result->path = NULL;
   result->path_length = 0;

   if (!trouver_depart_arrivee(maze, &depart, &arrivee))
      return false;
   size_t n = maze->width * maze->height;
   bool *ferme = calloc(n, sizeof(bool));
   size_t *parent = malloc(n * sizeof(size_t));
   size_t *g = malloc(n * sizeof(size_t));
   result->explored = calloc(n, sizeof(size_t));
   Tas *tas = tas_creer(sizeof(NoeudAStar), comparer_noeuds);
   if (!ferme || !parent || !g || !result->explored || !tas)
   {
      free(ferme);
      free(parent);
      free(g);
      solver_result_free(result);
      tas_liberer(&tas);
      return false;
   }
   for (size_t i = 0; i < n; i++)
      g[i] = SIZE_MAX;
   g[depart] = 0;
   noeud.indice = depart;
   noeud.f = heuristique(maze, depart, arrivee);
   tas_inserer(tas, &noeud);

   while (tas_extraire(tas, &noeud))
   {
      courant = noeud.indice;
      if (ferme[courant])
         continue;
      ferme[courant] = true;
      result->explored[result->explored_count++] = courant;
      if (courant == arrivee)
         break;
      compteur_voisins = maze_neighbors(maze, courant % maze->width, courant / maze->width, voisins);
      for (size_t k = 0; k < compteur_voisins; k++)
      {
         size_t voisin = voisins[k];
         if (!ferme[voisin] && g[courant] + 1 < g[voisin])
         {
            g[voisin] = g[courant] + 1;
            parent[voisin] = courant;
            noeud.indice = voisin;
            noeud.f = g[voisin] + heuristique(maze, voisin, arrivee);
            tas_inserer(tas, &noeud);
         }
      }
   }

   if (ferme[arrivee] && !solver_construire_chemin(parent, depart, arrivee, result))
   {
      free(ferme);
      free(parent);
      free(g);
      tas_liberer(&tas);
      solver_result_free(result);
      return false;
   }

   free(ferme);
   free(parent);
   free(g);
   tas_liberer(&tas);
   return true;
}
