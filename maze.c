#include "maze.h"

#include <stdint.h>
#include <stdlib.h>

bool maze_init(Maze *maze, size_t width, size_t height)
{
    if (maze == NULL || width == 0 || height == 0) {
        return false;
    }

    /* Vérifie que le nombre de cases ne déborde pas. */
    if (width > SIZE_MAX / height) {
        return false;
    }

    size_t count = width * height;

    /* Vérifie que la taille de l'allocation ne déborde pas. */
    if (count > SIZE_MAX / sizeof(MazeCell)) {
        return false;
    }

    MazeCell *cells = calloc(count, sizeof(MazeCell));
    if (cells == NULL) {
        return false;
    }

    maze->width = width;
    maze->height = height;
    maze->cells = cells;

    return true;
}

void maze_destroy(Maze *maze)
{
    if (maze == NULL) {
        return;
    }

    free(maze->cells);

    maze->cells = NULL;
    maze->width = 0;
    maze->height = 0;
}

bool maze_in_bounds(const Maze *maze, size_t x, size_t y)
{
    return maze != NULL
        && maze->cells != NULL
        && x < maze->width
        && y < maze->height;
}

bool maze_get_cell(
    const Maze *maze,
    size_t x,
    size_t y,
    MazeCellType *type
)
{
    if (!maze_in_bounds(maze, x, y) || type == NULL) {
        return false;
    }

    size_t index = y * maze->width + x;
    *type = maze->cells[index].type;

    return true;
}

bool maze_set_cell(
    Maze *maze,
    size_t x,
    size_t y,
    MazeCellType type
)
{
    if (!maze_in_bounds(maze, x, y)) {
        return false;
    }

    switch (type) {
        case CELL_EMPTY:
        case CELL_WALL:
        case CELL_START:
        case CELL_EXIT:
            break;

        default:
            return false;
    }

    size_t index = y * maze->width + x;

    /* Il ne peut y avoir qu'un seul départ et une seule arrivée. */
    if (type == CELL_START || type == CELL_EXIT) {
        size_t count = maze->width * maze->height;

        for (size_t i = 0; i < count; i++) {
            if (maze->cells[i].type == type) {
                maze->cells[i].type = CELL_EMPTY;
            }
        }
    }

    maze->cells[index].type = type;
    return true;
}

size_t maze_neighbors(const Maze *maze, size_t x, size_t y, size_t voisins[4])
{
    if (!maze_in_bounds(maze, x, y) || voisins == NULL) {
        return 0;
    }

    size_t compteur = 0;
    MazeCellType type;

    /* Droite */
    if (maze_in_bounds(maze, x + 1, y) && maze_get_cell(maze, x + 1, y, &type) && type != CELL_WALL) {
        voisins[compteur++] = y * maze->width + (x + 1);
    }

    /* Bas */
    if (maze_in_bounds(maze, x, y + 1) && maze_get_cell(maze, x, y + 1, &type) && type != CELL_WALL) {
        voisins[compteur++] = (y + 1) * maze->width + x;
    }

    /* Gauche */
    if (x > 0 && maze_in_bounds(maze, x - 1, y) && maze_get_cell(maze, x - 1, y, &type) && type != CELL_WALL) {
        voisins[compteur++] = y * maze->width + (x - 1);
    }

    /* Haut */
    if (y > 0 && maze_in_bounds(maze, x, y - 1) && maze_get_cell(maze, x, y - 1, &type) && type != CELL_WALL) {
        voisins[compteur++] = (y - 1) * maze->width + x;
    }

    return compteur;
}