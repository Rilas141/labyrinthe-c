#include "maze.h"
#include "solver.h"
#include "maze_io.h"

#include <stdio.h>
#include <stdlib.h>

/* Affiche la grille dans le terminal : '#' mur, 'S', 'E','*' pour les cases du chemin, '.' pour les autres. */
void afficher(const Maze *maze, const SolverResult *result)
{
    for (size_t y = 0; y < maze->height; y++) {
        for (size_t x = 0; x < maze->width; x++) {
            size_t index = y * maze->width + x;
            MazeCellType type = maze->cells[index].type;
            char c;

            if (type == CELL_START) {
                c = 'S';
            } else if (type == CELL_EXIT) {
                c = 'E';
            } else if (result != NULL && result->path != NULL) {
                bool in_path = false;
                for (size_t i = 0; i < result->path_length; i++) {
                    if (result->path[i] == index) {
                        in_path = true;
                        break;
                    }
                }
                c = in_path ? '*' : type_vers_caractere(type);
            } else {
                c = type_vers_caractere(type);
            }

            fputc(c, stdout);
        }
        fputc('\n', stdout);
    }
    printf("Cases explorées : %zu\n", result->explored_count);
    printf("Longueur du chemin : %zu\n", result->path_length);
}
/* Pose les murs de la grille de test (7 x 5) :
   rangées 0 et 4 pleines, rangées 1 et 3 pleines sauf la colonne 0. */
void construire_grille(Maze *m)
{
    for (size_t x = 0; x < m->width; x++) {
        maze_set_cell(m, x, 0, CELL_WALL);
        maze_set_cell(m, x, m->height - 1, CELL_WALL);
    }
    for (size_t x = 1; x < m->width; x++) {
        maze_set_cell(m, x, 1, CELL_WALL);
        maze_set_cell(m, x, 3, CELL_WALL);
    }
}
/* Un cas de test : construit, cherche, affiche, libère.
Renvoie 1 si tout s'est bien passé. */
int test_chemin_normal(void)
{
    Maze m;
    SolverResult r;
    int success = 1;
    if (!maze_init(&m, 7, 5)) {
        printf("Échec de l'initialisation du labyrinthe.\n");
        return 0;
    }
    construire_grille(&m);
    maze_set_cell(&m, 0, 1, CELL_START);
    maze_set_cell(&m, 6, 2, CELL_EXIT);
    if (!solver_bfs(&m, &r)) {
        printf("Échec de la recherche du chemin.\n");
        maze_destroy(&m);
        return 0;
    }
    afficher(&m, &r);
    if (r.path_length == 8) {
        printf("Longueur %zu.\n", r.path_length);
    } else {
        printf("Aucun chemin trouvé.\n");
        success = 0;
    }
    solver_result_free(&r);
    maze_destroy(&m);
    return success;
}

int test_sans_chemin(void)
{
    Maze m;
    SolverResult r;
    int success = 1;
    if (!maze_init(&m, 7, 5)) {
        printf("Échec de l'initialisation du labyrinthe.\n");
        return 0;
    }
    construire_grille(&m);
    maze_set_cell(&m, 0, 1, CELL_START);
    maze_set_cell(&m, 6, 2, CELL_EXIT);
    maze_set_cell(&m, 3, 2, CELL_WALL);
    if (!solver_bfs(&m, &r)) {
        printf("Échec de la recherche du chemin.\n");
        maze_destroy(&m);
        return 0;
    }
    afficher(&m, &r);
    if (r.path_length != 0) {
        printf("Un chemin de longueur %zu a été trouvé, il ne devrait pas y en avoir.\n", r.path_length);
        success = 0;
    } 
    solver_result_free(&r);
    maze_destroy(&m);
    return success;
}

int test_depart_colle_arrivee(void)
{
    Maze m;
    SolverResult r;
    int success = 1;
    if (!maze_init(&m, 7, 5)) {
        printf("Échec de l'initialisation du labyrinthe.\n");
        return 0;
    }
    construire_grille(&m);
    maze_set_cell(&m, 2, 2, CELL_START);
    maze_set_cell(&m, 3, 2, CELL_EXIT);
    if (!solver_bfs(&m, &r)) {
        printf("Échec de la recherche du chemin.\n");
        maze_destroy(&m);
        return 0;
    }
    afficher(&m, &r);
    if (r.path_length == 2) {
        printf("Longueur %zu.\n", r.path_length);
    } else {
        printf("Aucun chemin trouvé.\n");
        success = 0;
    }
    solver_result_free(&r);
    maze_destroy(&m);
    return success;
}

int test_sauvegarde(void)
{
    Maze m1, m2;
    SolverResult r1, r2;
    int success = 1;
    if (!maze_init(&m1, 7, 5)) {
        printf("Échec de l'initialisation du labyrinthe.\n");
        return 0;
    }
    construire_grille(&m1);
    maze_set_cell(&m1, 0, 1, CELL_START);
    maze_set_cell(&m1, 6, 2, CELL_EXIT);
    if (!solver_bfs(&m1, &r1)) {
        printf("Échec de la recherche du chemin.\n");
        success = 0;
    }
    if (!maze_save(&m1, "test.txt")) {
        printf("Échec de la sauvegarde du labyrinthe.\n");
        success = 0;
    }
    if (!maze_load(&m2, "test.txt")) {
        printf("Échec du chargement du labyrinthe.\n");
        solver_result_free(&r1);
        maze_destroy(&m1);
        return 0;
    }
    if (!solver_bfs(&m2, &r2)) {
        printf("Échec de la recherche du chemin.\n");
        success = 0;
    }
    if (r1.path_length != r2.path_length) {
        printf("Les deux chemins n'ont pas la même longueur.\n");
        success = 0;
    }
    afficher(&m1, &r1);
    afficher(&m2, &r2);
    solver_result_free(&r1);
    solver_result_free(&r2);
    maze_destroy(&m1);
    maze_destroy(&m2);
    return success;
}

int main(void)
{
    if (test_chemin_normal()) {
        printf("test_chemin_normal : OK\n");
    } else {
        printf("test_chemin_normal : ÉCHEC\n");
    }
    if (test_sans_chemin()) {
        printf("test_sans_chemin : OK\n");
    } else {
        printf("test_sans_chemin : ÉCHEC\n");
    }
    if (test_depart_colle_arrivee()) {
        printf("test_depart_colle_arrivee : OK\n");
    } else {
        printf("test_depart_colle_arrivee : ÉCHEC\n");
    }
    if (test_sauvegarde()) {
        printf("test_sauvegarde : OK\n");
    } else {
        printf("test_sauvegarde : ÉCHEC\n");
    }
    exit(EXIT_SUCCESS);
}