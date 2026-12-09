#ifndef EDITOR_H
#define EDITOR_H

#include "render.h"

/* Convertit un clic en case (x, y) de la grille, carree ou hexagonale.
   false si le clic est hors de la grille. */
bool editor_position_case(const Maze *maze, bool hexa, int souris_x, int souris_y,
                         size_t *x, size_t *y);
bool editor_modifier_case(Maze *maze, bool hexa, int souris_x, int souris_y,
                          MazeCellType outil);

#endif
