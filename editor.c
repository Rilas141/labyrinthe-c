#include "editor.h"

bool editor_position_case(const Maze *maze, int souris_x, int souris_y,
                         size_t *x, size_t *y)
{
    if (maze == NULL || maze->cells == NULL || x == NULL || y == NULL) {
        return false;
    }

    DispositionGrille disposition = render_disposition(maze);
    int dx = souris_x - disposition.x;
    int dy = souris_y - disposition.y;

    /* Un clic dans la barre d'outils ne doit pas modifier la grille. */
    if (dx < 0 || dy < 0) {
        return false;
    }

    *x = (size_t)(dx / disposition.taille_case);
    *y = (size_t)(dy / disposition.taille_case);
    return maze_in_bounds(maze, *x, *y);
}

bool editor_modifier_case(Maze *maze, int souris_x, int souris_y, MazeCellType outil)
{
    size_t x;
    size_t y;
    MazeCellType ancien_type;

    if (!editor_position_case(maze, souris_x, souris_y, &x, &y)) {
        return false;
    }
    if (!maze_get_cell(maze, x, y, &ancien_type)) {
        return false;
    }
    if (ancien_type == outil) {
        return false;
    }

    return maze_set_cell(maze, x, y, outil);
}
