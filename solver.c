#include "solver.h"

#include <stdlib.h>
#include <stdbool.h>

/* Trouve l'indice de la case de départ et de la case d'arrivée.
   Renvoie false s'il manque l'une des deux. */
bool trouver_depart_arrivee(const Maze *maze, size_t *depart, size_t *arrivee)
{
    bool depart_trouve = false;
    bool arrivee_trouvee = false;

    for (size_t i = 0; i < maze->width * maze->height; i++) {
        MazeCellType type = maze->cells[i].type;
        if (type == CELL_START) {
            *depart = i;
            depart_trouve = true;
        } else if (type == CELL_EXIT) {
            *arrivee = i;
            arrivee_trouvee = true;
        }
    }

    return depart_trouve && arrivee_trouvee;
}

/* Libère les tableaux du résultat et le remet à zéro. */
void solver_result_free(SolverResult *result)
{
    if (result == NULL) {
        return;
    }

    free(result->explored);
    free(result->path);
    result->explored = NULL;
    result->path = NULL;
    result->explored_count = 0;
    result->path_length = 0;
}

/* Recherche en largeur du départ vers l'arrivée.
   Remplit result. Renvoie false en cas d'erreur
   (pas de départ ou d'arrivée, allocation impossible). */
bool solver_bfs(const Maze *maze, SolverResult *result)
{
    size_t depart, arrivee;
    size_t n;
    size_t *file = NULL;
    size_t tete = 0, queue = 0;
    bool *visite = NULL;
    size_t *parent = NULL;
    size_t voisins[4];
    size_t compteur_voisins;
    size_t courant;

    result->explored = NULL;
    result->explored_count = 0;
    result->path = NULL;
    result->path_length = 0;

    if (!trouver_depart_arrivee(maze, &depart, &arrivee)) {
        return false;
    }

    n = maze->width * maze->height;
    file = (size_t *)calloc(n, sizeof(size_t));
    visite = (bool *)calloc(n, sizeof(bool));
    parent = (size_t *)calloc(n, sizeof(size_t));
    result->explored = (size_t *)calloc(n, sizeof(size_t));
    if (!file || !visite || !parent || !result->explored) {
        solver_result_free(result);
        free(file);
        free(visite);
        free(parent);
        return false;
    }

    file[queue++] = depart;
    visite[depart] = true;

    while (tete < queue) {
        courant = file[tete++];
        result->explored[result->explored_count++] = courant;

        if (courant == arrivee) {
            break;
        }

        compteur_voisins = maze_neighbors(maze, courant % maze->width, courant / maze->width, voisins);
        for (size_t i = 0; i < compteur_voisins; i++) {
            size_t voisin = voisins[i];
            if (!visite[voisin]) {
                visite[voisin] = true;
                parent[voisin] = courant;
                file[queue++] = voisin;
            }
        }
    }

    if (courant == arrivee) {
        size_t longueur_chemin = 0;
        for (size_t p = arrivee; p != depart; p = parent[p]) {
            longueur_chemin++;
        }
        longueur_chemin++;

        result->path = (size_t *)malloc(longueur_chemin * sizeof(size_t));
        if (!result->path) {
            solver_result_free(result);
            free(file);
            free(visite);
            free(parent);
            return false;
        }

        result->path_length = longueur_chemin;
        for (size_t i = longueur_chemin; i > 0; i--) {
            result->path[i - 1] = courant;
            courant = parent[courant];
        }
    }

    free(file);
    free(visite);
    free(parent);

    return true;
}