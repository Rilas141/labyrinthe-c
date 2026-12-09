#ifndef MAZE_H
#define MAZE_H

#include <stdbool.h>
#include <stddef.h>

/* Types de case : vide, mur, depart (S), arrivee (E). */
typedef enum {
    CELL_EMPTY,
    CELL_WALL,
    CELL_START,
    CELL_EXIT
} MazeCellType;

typedef struct {
    MazeCellType type;
} MazeCell;

/* Grille de width x height cases, rangees ligne par ligne :
   la case (x, y) a l'indice y * width + x dans cells. */
typedef struct {
    size_t width;
    size_t height;
    MazeCell *cells;
} Maze;

/* Alloue une grille vide (false si la taille est invalide ou si malloc echoue). */
bool maze_init(Maze *maze, size_t width, size_t height);
/* Libere la grille. */
void maze_destroy(Maze *maze);

/* true si (x, y) est dans la grille. */
bool maze_in_bounds(const Maze *maze, size_t x, size_t y);

/* Lit le type de la case (x, y). false si (x, y) est hors de la grille. */
bool maze_get_cell(
    const Maze *maze,
    size_t x,
    size_t y,
    MazeCellType *type
);

/* Modifie la case (x, y). false si (x, y) est hors de la grille.
   Placer un depart (ou une arrivee) efface l'ancien : il n'y en a qu'un. */
bool maze_set_cell(
    Maze *maze,
    size_t x,
    size_t y,
    MazeCellType type
);

/* Range dans voisins les indices des cases voisines accessibles (pas des murs),
   dans l'ordre droite, bas, gauche, haut. Renvoie leur nombre (0 a 4). */
size_t maze_neighbors(const Maze *maze, size_t x, size_t y, size_t voisins[4]);

#endif