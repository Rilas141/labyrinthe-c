/* Comparaison des algorithmes de recherche (rendu final).
   Usage : ./compare [fichier1.txt fichier2.txt ...]
   Sans argument : les quatre fichiers du dossier exemples/.

   Pour chaque labyrinthe et chaque algorithme, affiche une ligne :
   fichier, algorithme, cases explorées, longueur du chemin, temps moyen.

   Notion : tableau de pointeurs de fonctions (chapitre 13) — les trois
   algorithmes ont la même signature, on peut donc les ranger dans un tableau
   et les appeler dans une boucle. */
#include "maze.h"
#include "maze_io.h"
#include "solver.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* Un seul appel est trop court pour clock() : on le répète pour mesurer
   un temps moyen (clock() n'avance que par millisecondes sous Windows). */
#define REPETITIONS 100000

typedef struct
{
   const char *nom;
   bool (*chercher)(const Maze *maze, SolverResult *result);
} Algorithme;

static const Algorithme ALGORITHMES[] = {
    {"BFS", solver_bfs},
    {"DFS", solver_dfs},
    {"A*", solver_astar}};
static const size_t NB_ALGORITHMES = sizeof(ALGORITHMES) / sizeof(ALGORITHMES[0]);

/* Lance un algorithme sur un labyrinthe et affiche une ligne du tableau. */
static void comparer_un(const char *fichier, const Maze *maze, const Algorithme *algo)
{
   SolverResult r;
   if (!algo->chercher(maze, &r))
   {
      printf("%-24s %-4s erreur\n", fichier, algo->nom);
      return;
   }

   clock_t debut = clock();
   for (size_t i = 0; i < REPETITIONS; i++)
   {
      SolverResult r_temp;
      algo->chercher(maze, &r_temp);
      solver_result_free(&r_temp);
   }
   clock_t fin = clock();
   double temps_moyen = (double)(fin - debut) * 1000000.0 / CLOCKS_PER_SEC / REPETITIONS;

   if (r.path_length > 0)
      printf("%-24s %-4s %9zu %7zu %10.2f\n",
             fichier,
             algo->nom,
             r.explored_count,
             r.path_length,
             temps_moyen);
   else
      printf("%-24s %-4s %9zu %7s %10.2f\n",
             fichier,
             algo->nom,
             r.explored_count,
             "aucun",
             temps_moyen);

   solver_result_free(&r);
}

int main(int argc, char *argv[])
{
   const char *par_defaut[] = {
       "exemples/simple.txt",
       "exemples/demo.txt",
       "exemples/sans_chemin.txt",
       "exemples/grand.txt" /* grande grille ouverte : c'est là que les
                               différences entre algorithmes se voient */
   };

   const char **fichiers;
   size_t nb_fichiers;
   if (argc > 1)
   {
      fichiers = (const char **)(argv + 1);
      nb_fichiers = argc - 1;
   }
   else
   {
      fichiers = par_defaut;
      nb_fichiers = sizeof(par_defaut) / sizeof(par_defaut[0]);
   }

   printf("%-24s %-4s %9s %7s %10s\n", "Fichier", "Algo", "Explorees", "Chemin", "Temps(us)");
   for (size_t i = 0; i < nb_fichiers; i++)
   {
      Maze maze;
      if (!maze_load(&maze, fichiers[i]))
      {
         fprintf(stderr, "Erreur lors du chargement du labyrinthe %s\n", fichiers[i]);
         continue;
      }
      for (size_t j = 0; j < NB_ALGORITHMES; j++)
      {
         comparer_un(fichiers[i], &maze, &ALGORITHMES[j]);
      }
      maze_destroy(&maze);
   }
   return EXIT_SUCCESS;
}
