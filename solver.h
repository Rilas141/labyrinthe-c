#ifndef SOLVER_H
#define SOLVER_H

#include "maze.h"

typedef struct {
    size_t *explored;
    size_t explored_count;
    size_t *path;
    size_t path_length;
} SolverResult;

/* Tous les algorithmes ont la même signature : l'interface (main.c)
   peut appeler l'un ou l'autre, l'affichage bleu/jaune est le même.
   Ils renvoient false en cas d'erreur (pas de S ou de E, allocation). */
bool solver_bfs(const Maze *maze, SolverResult *result);
bool solver_dfs(const Maze *maze, SolverResult *result);
bool solver_astar(const Maze *maze, SolverResult *result);

void solver_result_free(SolverResult *result);

/* Outils partagés par les algorithmes. */

/* Défini dans solver.c : indices de S et de E (false s'il en manque un). */
bool trouver_depart_arrivee(const Maze *maze, size_t *depart, size_t *arrivee);

/* Défini dans solver_dfs.c : remonte parent[] de arrivee jusqu'à depart et
   range le chemin de S vers E dans result->path. false si malloc échoue. */
bool solver_construire_chemin(const size_t *parent, size_t depart, size_t arrivee,
                              SolverResult *result);

#endif
