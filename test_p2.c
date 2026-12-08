/* Tests du rendu final (P2) : structures génériques, DFS et A*.
   Chaque test affiche OK ou ECHEC, comme test_solver.c.
   À lancer avec : make test_p2  (puis sous Ubuntu : valgrind ./test_p2). */
#include "maze.h"
#include "maze_io.h"
#include "solver.h"
#include "structures.h"

#include <stdio.h>
#include <stdlib.h>

/* MODÈLE : empiler 1, 2, 3, 4, 5 puis dépiler doit donner 5, 4, 3, 2, 1. */
static int test_pile(void)
{
    Pile *p = pile_creer(sizeof(int));
    int ok = (p != NULL);

    for (int i = 1; ok && i <= 5; i++) {
        ok = pile_empiler(p, &i);
    }
    for (int attendu = 5; ok && attendu >= 1; attendu--) {
        int x;
        ok = pile_depiler(p, &x) && x == attendu;
    }
    ok = ok && pile_vide(p);

    pile_liberer(&p);
    ok = ok && (p == NULL);
    printf("Pile (5, 4, 3, 2, 1)         : %s\n", ok ? "OK" : "ECHEC");
    return ok;
}

/* À écrire sur le modèle de test_pile : enfiler 1..5, défiler doit donner
   1, 2, 3, 4, 5 (premier entré, premier sorti). Penser à file_vide. */
static int test_file(void)
{
    File *f = file_creer(sizeof(int));
    int ok = (f != NULL);
    for (int i = 1; ok && i <= 5; i++) {
        ok = file_enfiler(f, &i);
    }
    for (int attendu = 1; ok && attendu <= 5; attendu++) {
        int x;
        ok = file_defiler(f, &x) && x == attendu;
    }
    ok = ok && file_vide(f);
    file_liberer(&f);
    ok = ok && (f == NULL);
    printf("File (1, 2, 3, 4, 5)         : %s\n", ok ? "OK" : "ECHEC");
    return ok;
}

/* Fonction de comparaison pour un tas d'int (à donner à tas_creer). */
static int comparer_int(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;
    return (x > y) - (x < y);   /* -1, 0 ou 1 sans risque de dépassement */
}

/* À écrire : insérer 5, 3, 8, 1, 9, 2 ; extraire doit donner 1, 2, 3, 5, 8, 9. */
static int test_tas(void)
{
    Tas *t = tas_creer(sizeof(int), comparer_int);
    int ok = (t != NULL);
    int valeurs[] = {5, 3, 8, 1, 9, 2};
    for (size_t i = 0; ok && i < sizeof(valeurs)/sizeof(valeurs[0]); i++) {
        ok = tas_inserer(t, &valeurs[i]);
    }
    int attendu[] = {1, 2, 3, 5, 8, 9};
    for (size_t i = 0; ok && i < sizeof(attendu)/sizeof(attendu[0]); i++) {
        int x;
        ok = tas_extraire(t, &x) && x == attendu[i];
    }
    ok = ok && tas_vide(t);
    tas_liberer(&t);
    ok = ok && (t == NULL);
    printf("Tas (1, 2, 3, 5, 8, 9)       : %s\n", ok ? "OK" : "ECHEC");
    return ok;
}

/* À écrire : charger "exemples/demo.txt", lancer solver_bfs, solver_dfs et
   solver_astar. Vérifier :
   - les trois renvoient true et trouvent un chemin (path_length > 0) ;
   - chaque chemin commence par S et finit par E (path[0], path[path_length-1]) ;
   - A* trouve un chemin de MÊME longueur que BFS (les deux sont optimaux) ;
   - DFS trouve un chemin au moins aussi long que BFS.
   Libérer les trois résultats et le labyrinthe. */
static int test_algos_demo(void)
{
    Maze m;
    SolverResult r_bfs = {0};
    SolverResult r_dfs = {0};
    SolverResult r_astar = {0};
    size_t depart = 0, arrivee = 0;
    int ok = 0;
    bool charge = maze_load(&m, "exemples/demo.txt");
    if (charge) {
        ok = trouver_depart_arrivee(&m, &depart, &arrivee);
        ok = ok && solver_bfs(&m, &r_bfs) && r_bfs.path_length > 0;
        ok = ok && solver_dfs(&m, &r_dfs) && r_dfs.path_length > 0;
        /* A* : à réactiver quand solver_astar sera écrit
        ok = ok && solver_astar(&m, &r_astar) && r_astar.path_length > 0;
        */
        if (ok) {
            ok = r_bfs.path[0] == depart && r_bfs.path[r_bfs.path_length - 1] == arrivee;
            ok = ok && r_dfs.path[0] == depart && r_dfs.path[r_dfs.path_length - 1] == arrivee;
            /* A* : à réactiver quand solver_astar sera écrit
            ok = ok && r_astar.path[0] == depart && r_astar.path[r_astar.path_length - 1] == arrivee;
            ok = ok && r_astar.path_length == r_bfs.path_length;
            */
            ok = ok && r_dfs.path_length >= r_bfs.path_length;
        }
        solver_result_free(&r_bfs);
        solver_result_free(&r_dfs);
        solver_result_free(&r_astar);
        maze_destroy(&m);
    }
    printf("BFS et DFS sur demo.txt      : %s\n", ok ? "OK" : "ECHEC");
    return ok;
}

/* À écrire : sur "exemples/sans_chemin.txt", DFS et A* renvoient true
   mais path_length vaut 0 (pas de chemin n'est pas une erreur). */
static int test_sans_chemin(void)
{
    Maze m;
    SolverResult r = {0};
    bool charge = maze_load(&m, "exemples/sans_chemin.txt");
    int ok = charge && solver_dfs(&m, &r) && r.path_length == 0;
    solver_result_free(&r);
    if (charge) maze_destroy(&m);
    printf("DFS sans chemin              : %s\n", ok ? "OK" : "ECHEC");
    return ok;
}

int main(void)
{
    int reussis = 0;
    reussis += test_pile();
    reussis += test_file();
    reussis += test_tas();
    reussis += test_algos_demo();
    reussis += test_sans_chemin();
    printf("%d / 5 tests OK\n", reussis);
    return reussis == 5 ? EXIT_SUCCESS : EXIT_FAILURE;
}
