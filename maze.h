#ifndef MAZE_H
#define MAZE_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    CELL_EMPTY,
    CELL_WALL,
    CELL_START,
    CELL_EXIT
} MazeCellType;

typedef struct {
    MazeCellType type;
} MazeCell;

typedef struct {
    size_t width;
    size_t height;
    MazeCell *cells;
} Maze;

bool maze_init(Maze *maze, size_t width, size_t height);
void maze_destroy(Maze *maze);

bool maze_in_bounds(const Maze *maze, size_t x, size_t y);

bool maze_get_cell(
    const Maze *maze,
    size_t x,
    size_t y,
    MazeCellType *type
);

bool maze_set_cell(
    Maze *maze,
    size_t x,
    size_t y,
    MazeCellType type
);


size_t maze_neighbors(const Maze *maze, size_t x, size_t y, size_t voisins[4]);

#endif