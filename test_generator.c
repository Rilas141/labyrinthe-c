/* Tests de la generation automatique (Kruskal + Union-Find, zones).
   Pour chaque grille generee, on verifie :
   - que toutes les cases ouvertes sont reliees (aucune zone fermee) ;
   - que le labyrinthe est "parfait" : nombre de cases ouvertes = 2 x salles - 1
     (on a casse exactement salles - 1 murs, comme dans un arbre) ;
   - que BFS trouve un chemin de S a E ;
   - avec des zones : exactement (nombre de zones - 1) points de sortie. */

#include <stdio.h>
#include <stdlib.h>

#include "generator.h"
#include "solver.h"

static int nb_echecs = 0;

static void verifier(bool condition, const char *nom)
{
    printf("%s : %s\n", nom, condition ? "OK" : "ECHEC");
    if (!condition) {
        nb_echecs++;
    }
}

/* Parcours en largeur depuis la case 0 ouverte trouvee :
   renvoie le nombre de cases ouvertes atteintes. */
static size_t cases_atteignables(const Maze *maze)
{
    size_t n = maze->width * maze->height;
    size_t *file = (size_t *)malloc(n * sizeof(size_t));
    bool *vu = (bool *)calloc(n, sizeof(bool));
    size_t tete = 0;
    size_t queue = 0;
    size_t voisins[4];

    for (size_t i = 0; i < n && queue == 0; ++i) {
        if (maze->cells[i].type != CELL_WALL) {
            file[queue++] = i;
            vu[i] = true;
        }
    }
    while (tete < queue) {
        size_t c = file[tete++];
        size_t nb = maze_neighbors(maze, c % maze->width, c / maze->width, voisins);
        for (size_t k = 0; k < nb; ++k) {
            if (!vu[voisins[k]]) {
                vu[voisins[k]] = true;
                file[queue++] = voisins[k];
            }
        }
    }
    free(file);
    free(vu);
    return queue;
}

static void tester_grille(size_t largeur, size_t hauteur,
                          size_t zones_x, size_t zones_y, unsigned graine)
{
    Maze maze = {0};
    char nom[100];
    size_t n = largeur * hauteur;
    unsigned char *sorties = (unsigned char *)calloc(n, sizeof(unsigned char));

    if (!maze_init(&maze, largeur, hauteur) || sorties == NULL) {
        verifier(false, "allocation");
        free(sorties);
        return;
    }

    bool ok = generator_zones(&maze, graine, zones_x, zones_y, sorties);
    snprintf(nom, sizeof(nom), "generation %zux%zu zones %zux%zu", largeur, hauteur,
             zones_x, zones_y);
    verifier(ok, nom);

    size_t ouvertes = 0;
    size_t salles = 0;
    size_t nb_sorties = 0;
    for (size_t i = 0; i < n; ++i) {
        size_t x = i % largeur;
        size_t y = i / largeur;
        if (maze.cells[i].type != CELL_WALL) {
            ouvertes++;
        }
        if (x % 2 == 1 && y % 2 == 1 && x < largeur - 1 && y < hauteur - 1) {
            salles++;
        }
        if (sorties[i] == GENERATOR_SORTIE) {
            nb_sorties++;
        }
    }

    snprintf(nom, sizeof(nom), "  tout est relie");
    verifier(cases_atteignables(&maze) == ouvertes, nom);
    snprintf(nom, sizeof(nom), "  labyrinthe parfait (%zu cases, %zu salles)", ouvertes, salles);
    verifier(ouvertes == 2 * salles - 1, nom);
    snprintf(nom, sizeof(nom), "  %zu points de sortie", nb_sorties);
    verifier(nb_sorties == zones_x * zones_y - 1, nom);

    SolverResult resultat = {0};
    verifier(solver_bfs(&maze, &resultat) && resultat.path_length > 0,
             "  BFS trouve un chemin de S a E");
    solver_result_free(&resultat);

    /* Meme graine => meme labyrinthe (utile pour rejouer une demo). */
    Maze copie = {0};
    if (maze_init(&copie, largeur, hauteur)) {
        generator_zones(&copie, graine, zones_x, zones_y, NULL);
        bool identique = true;
        for (size_t i = 0; i < n; ++i) {
            if (copie.cells[i].type != maze.cells[i].type) {
                identique = false;
            }
        }
        verifier(identique, "  meme graine, meme labyrinthe");
        maze_destroy(&copie);
    }

    free(sorties);
    maze_destroy(&maze);
}

int main(void)
{
    tester_grille(31, 21, 1, 1, 42);      /* Kruskal classique */
    tester_grille(15, 11, 1, 1, 7);
    tester_grille(101, 69, 1, 1, 123);
    tester_grille(32, 20, 1, 1, 5);       /* tailles paires */
    tester_grille(31, 21, 2, 2, 42);      /* avec zones */
    tester_grille(51, 35, 4, 3, 99);
    tester_grille(101, 69, 4, 4, 2024);

    Maze minuscule = {0};
    maze_init(&minuscule, 2, 2);
    verifier(!generator_kruskal(&minuscule, 1), "grille 2x2 refusee");
    maze_destroy(&minuscule);

    printf("%s\n", nb_echecs == 0 ? "Tous les tests de generation sont OK."
                                  : "Des tests de generation ont echoue.");
    return nb_echecs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
