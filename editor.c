#include "editor.h"

/* Grille carree : une simple division par la taille d'une case. */
static bool position_carre(const Maze *maze, const DispositionGrille *disposition,
                           int souris_x, int souris_y, size_t *x, size_t *y)
{
    int dx = souris_x - disposition->x;
    int dy = souris_y - disposition->y;

    /* Un clic dans la barre d'outils ne doit pas modifier la grille. */
    if (dx < 0 || dy < 0) {
        return false;
    }

    *x = (size_t)(dx / disposition->taille_case);
    *y = (size_t)(dy / disposition->taille_case);
    return maze_in_bounds(maze, *x, *y);
}

/* Grille hexagonale : les hexagones s'emboitent, une division ne suffit plus.
   On estime la ligne et la colonne, puis on teste les cases voisines de
   cette estimation et on garde celle dont le centre est le plus proche
   du clic. C'est exactement la case dans laquelle on a clique. */
static bool position_hexa(const Maze *maze, const DispositionGrille *disposition,
                          int souris_x, int souris_y, size_t *x, size_t *y)
{
    int taille = disposition->taille_case;
    int ligne_estimee = (souris_y - disposition->y) / disposition->pas_ligne;
    long meilleure_distance = -1;

    for (int ligne = ligne_estimee - 1; ligne <= ligne_estimee + 1; ++ligne) {
        if (ligne < 0 || ligne >= (int)maze->height) {
            continue;
        }
        int decalage = (ligne % 2 == 1) ? taille / 2 : 0;
        int colonne_estimee = (souris_x - disposition->x - decalage) / taille;

        for (int colonne = colonne_estimee - 1; colonne <= colonne_estimee + 1; ++colonne) {
            if (colonne < 0 || colonne >= (int)maze->width) {
                continue;
            }
            int px;
            int py;
            render_position_case(disposition, (size_t)colonne, (size_t)ligne, &px, &py);
            long ecart_x = souris_x - (px + taille / 2);
            long ecart_y = souris_y - (py + taille / 2);
            long distance = ecart_x * ecart_x + ecart_y * ecart_y;
            if (meilleure_distance < 0 || distance < meilleure_distance) {
                meilleure_distance = distance;
                *x = (size_t)colonne;
                *y = (size_t)ligne;
            }
        }
    }

    /* Trop loin de tout centre : le clic est a cote de la grille. */
    long rayon = taille / 2 + 1;
    return meilleure_distance >= 0 && meilleure_distance <= rayon * rayon;
}

bool editor_position_case(const Maze *maze, bool hexa, int souris_x, int souris_y,
                         size_t *x, size_t *y)
{
    if (maze == NULL || maze->cells == NULL || x == NULL || y == NULL) {
        return false;
    }

    DispositionGrille disposition = render_disposition(maze, hexa);
    if (souris_y < disposition.y) {
        return false;
    }
    if (hexa) {
        return position_hexa(maze, &disposition, souris_x, souris_y, x, y);
    }
    return position_carre(maze, &disposition, souris_x, souris_y, x, y);
}

bool editor_modifier_case(Maze *maze, bool hexa, int souris_x, int souris_y,
                          MazeCellType outil)
{
    size_t x;
    size_t y;
    MazeCellType ancien_type;

    if (!editor_position_case(maze, hexa, souris_x, souris_y, &x, &y)) {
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
