#ifndef SOLVER_H
#define SOLVER_H

#include "maze.h"

typedef struct {
    size_t *explored;
    size_t explored_count;
    size_t *path;
    size_t path_length;
} SolverResult;

bool solver_bfs(const Maze *maze, SolverResult *result);
bool solver_dfs(const Maze *maze, SolverResult *result);
bool solver_astar(const Maze *maze, SolverResult *result);

void solver_result_free(SolverResult *result);

bool trouver_depart_arrivee(const Maze *maze, size_t *depart, size_t *arrivee);

bool solver_construire_chemin(const size_t *parent, size_t depart, size_t arrivee,
                              SolverResult *result);

#endif
