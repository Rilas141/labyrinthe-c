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
void solver_result_free(SolverResult *result);

#endif