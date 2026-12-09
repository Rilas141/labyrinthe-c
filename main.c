#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "editor.h"
#include "generator.h"
#include "maze_io.h"
#include "render.h"
#include "solver.h"

/* Algorithmes proposes par le bouton ALGO.
   Seul BFS est branche ; DFS et A* seront ajoutes par Fathnel
   dans lancer_recherche(). */
typedef enum {
    ALGO_BFS,
    ALGO_DFS,
    ALGO_ASTAR
} Algorithme;

#define NB_ALGOS 3
static const char *noms_algos[NB_ALGOS] = {"BFS", "DFS", "A*"};

/* Tailles proposees par le bouton TAILLE (impaires pour Kruskal). */
#define NB_TAILLES 5
static const size_t tailles[NB_TAILLES][2] = {
    {15, 11}, {31, 21}, {51, 35}, {75, 51}, {101, 69}
};

typedef struct {
    Maze maze;
    SolverResult result;
    unsigned char *etat_cases; /* 0 normal, 1 explore, 2 chemin. */
    unsigned char *sorties;    /* 1 = point de sortie entre deux zones. */
    size_t nb_explorees;
    size_t nb_chemin;
    MazeCellType outil;
    Algorithme algo;
    size_t indice_taille;
    bool hexa;
    bool ouverte;
    bool pause;
    bool animation;
    Uint32 derniere_etape;
    unsigned delai;
    char message[160];
} Application;

static void changer_message(Application *appli, const char *texte)
{
    snprintf(appli->message, sizeof(appli->message), "%s", texte);
}

static void effacer_recherche(Application *appli)
{
    solver_result_free(&appli->result);
    for (size_t i = 0; i < appli->maze.width * appli->maze.height; ++i) {
        appli->etat_cases[i] = ETAT_NORMAL;
    }
    appli->nb_explorees = 0;
    appli->nb_chemin = 0;
    appli->animation = false;
    appli->pause = false;
}

/* Remplace la grille actuelle par "nouveau" (deja alloue).
   Les tableaux etat_cases et sorties sont recrees a la bonne taille.
   En cas d'echec, la grille actuelle est conservee et "nouveau" libere. */
static bool remplacer_grille(Application *appli, Maze nouveau)
{
    size_t n = nouveau.width * nouveau.height;
    unsigned char *etat_cases = (unsigned char *)calloc(n, sizeof(unsigned char));
    unsigned char *sorties = (unsigned char *)calloc(n, sizeof(unsigned char));
    if (etat_cases == NULL || sorties == NULL) {
        free(etat_cases);
        free(sorties);
        maze_destroy(&nouveau);
        changer_message(appli, "Memoire insuffisante. La grille actuelle est conservee.");
        return false;
    }
    effacer_recherche(appli);
    maze_destroy(&appli->maze);
    free(appli->etat_cases);
    free(appli->sorties);
    appli->maze = nouveau;
    appli->etat_cases = etat_cases;
    appli->sorties = sorties;
    return true;
}

/* Lance l'algorithme choisi (BFS, DFS ou A*), puis l'animation. */
static void lancer_recherche(Application *appli)
{
    bool ok = false;
    effacer_recherche(appli);
    switch (appli->algo) {
        case ALGO_BFS:
            ok = solver_bfs(&appli->maze, &appli->result);
            break;
        case ALGO_DFS:
            ok = solver_dfs(&appli->maze, &appli->result);
            break;
        case ALGO_ASTAR:
            ok = solver_astar(&appli->maze, &appli->result);
            break;
    }
    if (!ok) {
        changer_message(appli, "Recherche impossible. Placez un depart S et une arrivee E.");
        return;
    }
    appli->animation = true;
    appli->derniere_etape = SDL_GetTicks();
    if (appli->hexa) {
        changer_message(appli, "Recherche lancee. En hexagonal, les 6 voisins arriveront avec le code de Fathnel.");
    } else {
        changer_message(appli, "Recherche : exploration en bleu, puis chemin en jaune.");
    }
}

/* Genere un labyrinthe, avec ou sans zones. */
static void generer(Application *appli, bool avec_zones)
{
    unsigned graine = (unsigned)time(NULL) + SDL_GetTicks();
    bool ok;
    effacer_recherche(appli);
    if (avec_zones) {
        /* Environ une zone pour 12 colonnes et 10 lignes, entre 2 et 4. */
        size_t zones_x = appli->maze.width / 12;
        size_t zones_y = appli->maze.height / 10;
        if (zones_x < 2) {
            zones_x = 2;
        }
        if (zones_x > 4) {
            zones_x = 4;
        }
        if (zones_y < 2) {
            zones_y = 2;
        }
        if (zones_y > 4) {
            zones_y = 4;
        }
        ok = generator_zones(&appli->maze, graine, zones_x, zones_y, appli->sorties);
    } else {
        /* Pas de zones : on efface les anciens points de sortie. */
        for (size_t i = 0; i < appli->maze.width * appli->maze.height; ++i) {
            appli->sorties[i] = 0;
        }
        ok = generator_kruskal(&appli->maze, graine);
    }
    if (!ok) {
        changer_message(appli, "Generation impossible : grille trop petite ou memoire insuffisante.");
    } else if (avec_zones) {
        changer_message(appli, "Labyrinthe en zones genere. Les sorties entre zones sont en violet.");
    } else {
        changer_message(appli, "Labyrinthe genere avec Kruskal. B pour lancer la recherche.");
    }
}

static void traiter_action(Application *appli, ActionInterface choix)
{
    switch (choix) {
        case ACTION_MUR:
            appli->outil = CELL_WALL;
            break;
        case ACTION_GOMME:
            appli->outil = CELL_EMPTY;
            break;
        case ACTION_DEPART:
            appli->outil = CELL_START;
            break;
        case ACTION_ARRIVEE:
            appli->outil = CELL_EXIT;
            break;
        case ACTION_CHERCHER:
            lancer_recherche(appli);
            break;
        case ACTION_VIDER:
            effacer_recherche(appli);
            for (size_t i = 0; i < appli->maze.width * appli->maze.height; ++i) {
                appli->maze.cells[i].type = CELL_EMPTY;
                appli->sorties[i] = 0;
            }
            changer_message(appli, "Grille vide. Placez les murs, le depart et l'arrivee.");
            break;
        case ACTION_SAUVER:
            if (maze_save(&appli->maze, "labyrinthe.txt")) {
                changer_message(appli, "Grille enregistree dans labyrinthe.txt.");
            } else {
                changer_message(appli, "Impossible d'enregistrer labyrinthe.txt.");
            }
            break;
        case ACTION_CHARGER: {
            Maze labyrinthe_charge = {0};
            if (!maze_load(&labyrinthe_charge, "labyrinthe.txt")) {
                changer_message(appli, "Chargement impossible : labyrinthe.txt absent ou invalide.");
                break;
            }
            if (remplacer_grille(appli, labyrinthe_charge)) {
                changer_message(appli, "Labyrinthe charge. Vous pouvez le modifier ou lancer la recherche.");
            }
            break;
        }
        case ACTION_PAUSE:
            if (appli->animation) {
                appli->pause = !appli->pause;
                appli->derniere_etape = SDL_GetTicks();
            }
            break;
        case ACTION_PLUS_VITE:
            if (appli->delai > 5) {
                appli->delai -= 5;
            } else {
                appli->delai = 1;
            }
            break;
        case ACTION_MOINS_VITE:
            appli->delai += 5;
            if (appli->delai > 200) {
                appli->delai = 200;
            }
            break;
        case ACTION_ALGO:
            /* Passe a l'algorithme suivant : BFS -> DFS -> A* -> BFS. */
            if (appli->algo == ALGO_BFS) {
                appli->algo = ALGO_DFS;
            } else if (appli->algo == ALGO_DFS) {
                appli->algo = ALGO_ASTAR;
            } else {
                appli->algo = ALGO_BFS;
            }
            effacer_recherche(appli);
            changer_message(appli, "Algorithme change. B pour lancer la recherche.");
            break;
        case ACTION_GENERER:
            generer(appli, false);
            break;
        case ACTION_ZONES:
            generer(appli, true);
            break;
        case ACTION_HEXA:
            appli->hexa = !appli->hexa;
            effacer_recherche(appli);
            changer_message(appli, appli->hexa ? "Affichage hexagonal." : "Affichage carre.");
            break;
        case ACTION_TAILLE: {
            /* Taille suivante dans la liste, grille vide. */
            size_t suivante = (appli->indice_taille + 1) % NB_TAILLES;
            Maze nouveau = {0};
            if (!maze_init(&nouveau, tailles[suivante][0], tailles[suivante][1])) {
                changer_message(appli, "Memoire insuffisante. La grille actuelle est conservee.");
                break;
            }
            if (remplacer_grille(appli, nouveau)) {
                appli->indice_taille = suivante;
                changer_message(appli, "Nouvelle taille. G pour generer ou dessinez a la souris.");
            }
            break;
        }
        case ACTION_AUCUNE:
            break;
    }
}

static void gerer_clavier(Application *appli, SDLKey touche)
{
    switch (touche) {
        case SDLK_ESCAPE:
            appli->ouverte = false;
            break;
        case SDLK_1:
            traiter_action(appli, ACTION_MUR);
            break;
        case SDLK_2:
            traiter_action(appli, ACTION_GOMME);
            break;
        case SDLK_3:
            traiter_action(appli, ACTION_DEPART);
            break;
        case SDLK_4:
            traiter_action(appli, ACTION_ARRIVEE);
            break;
        case SDLK_b:
            traiter_action(appli, ACTION_CHERCHER);
            break;
        case SDLK_r:
            traiter_action(appli, ACTION_VIDER);
            break;
        case SDLK_F5:
            traiter_action(appli, ACTION_SAUVER);
            break;
        case SDLK_F9:
            traiter_action(appli, ACTION_CHARGER);
            break;
        case SDLK_SPACE:
            traiter_action(appli, ACTION_PAUSE);
            break;
        case SDLK_PLUS:
        case SDLK_EQUALS:
        case SDLK_KP_PLUS:
            traiter_action(appli, ACTION_PLUS_VITE);
            break;
        case SDLK_MINUS:
        case SDLK_KP_MINUS:
            traiter_action(appli, ACTION_MOINS_VITE);
            break;
        case SDLK_a:
            traiter_action(appli, ACTION_ALGO);
            break;
        case SDLK_g:
            traiter_action(appli, ACTION_GENERER);
            break;
        case SDLK_z:
            traiter_action(appli, ACTION_ZONES);
            break;
        case SDLK_h:
            traiter_action(appli, ACTION_HEXA);
            break;
        case SDLK_t:
            traiter_action(appli, ACTION_TAILLE);
            break;
        default:
            break;
    }
}

static void dessiner_case(Application *appli, int x, int y, bool effacer)
{
    MazeCellType type = appli->outil;
    if (effacer) {
        type = CELL_EMPTY;
    }

    if (editor_modifier_case(&appli->maze, appli->hexa, x, y, type)) {
        effacer_recherche(appli);
        changer_message(appli, "Grille modifiee. B pour lancer la recherche.");
    }
}

static void animer_recherche(Application *appli)
{
    if (!appli->animation || appli->pause) {
        return;
    }
    Uint32 maintenant = SDL_GetTicks();
    /* Le calcul BFS est deja termine. Ici on montre seulement son resultat.
       La limite laisse du temps pour les evenements, meme a grande vitesse. */
    for (unsigned etapes = 0; etapes < 128 && maintenant - appli->derniere_etape >= appli->delai; ++etapes) {
        appli->derniere_etape += appli->delai;
        if (appli->nb_explorees < appli->result.explored_count) {
            size_t indice = appli->result.explored[appli->nb_explorees++];
            appli->etat_cases[indice] = ETAT_EXPLORE;
        } else if (appli->nb_chemin < appli->result.path_length) {
            size_t indice = appli->result.path[appli->nb_chemin++];
            appli->etat_cases[indice] = ETAT_CHEMIN;
        } else {
            appli->animation = false;
            if (appli->result.path_length > 0) {
                changer_message(appli, "Chemin trouve : il est affiche en jaune.");
            } else {
                changer_message(appli, "Aucun chemin vers l'arrivee.");
            }
            break;
        }
    }
}

int main(int argc, char **argv)
{
    Application appli = {0};
    appli.outil = CELL_WALL;
    appli.delai = 20;
    appli.ouverte = true;
    appli.algo = ALGO_BFS;
    appli.indice_taille = 1;   /* 31 x 21, comme le prototype */
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [fichier_labyrinthe.txt]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (argc == 2) {
        if (!maze_load(&appli.maze, argv[1])) {
            fprintf(stderr, "Impossible de charger %s\n", argv[1]);
            return EXIT_FAILURE;
        }
    } else if (!maze_init(&appli.maze, 31, 21)) {
        fprintf(stderr, "Allocation du labyrinthe impossible.\n");
        return EXIT_FAILURE;
    }
    appli.etat_cases = (unsigned char *)calloc(appli.maze.width * appli.maze.height,
                                               sizeof(unsigned char));
    appli.sorties = (unsigned char *)calloc(appli.maze.width * appli.maze.height,
                                            sizeof(unsigned char));
    if (appli.etat_cases == NULL || appli.sorties == NULL) {
        free(appli.etat_cases);
        free(appli.sorties);
        maze_destroy(&appli.maze);
        return EXIT_FAILURE;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init : %s\n", SDL_GetError());
        free(appli.etat_cases);
        free(appli.sorties);
        maze_destroy(&appli.maze);
        return EXIT_FAILURE;
    }
    SDL_Surface *ecran = SDL_SetVideoMode(LARGEUR_FENETRE, HAUTEUR_FENETRE, 32, SDL_SWSURFACE);
    if (ecran == NULL) {
        fprintf(stderr, "SDL_SetVideoMode : %s\n", SDL_GetError());
        SDL_Quit();
        free(appli.etat_cases);
        free(appli.sorties);
        maze_destroy(&appli.maze);
        return EXIT_FAILURE;
    }
    SDL_WM_SetCaption("Labyrinthe - SDL 1.2 - Ghilas et Fathnel", NULL);
    changer_message(&appli, "Dessinez ou generez avec G, placez S et E, puis cliquez B LANCER.");
    while (appli.ouverte) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                appli.ouverte = false;
            } else if (event.type == SDL_KEYDOWN) {
                gerer_clavier(&appli, event.key.keysym.sym);
            } else if (event.type == SDL_MOUSEBUTTONDOWN) {
                ActionInterface choix = render_bouton(event.button.x, event.button.y);
                if (event.button.button == SDL_BUTTON_LEFT && choix != ACTION_AUCUNE) {
                    traiter_action(&appli, choix);
                } else if (event.button.button == SDL_BUTTON_LEFT ||
                           event.button.button == SDL_BUTTON_RIGHT) {
                    dessiner_case(&appli, event.button.x, event.button.y,
                                  event.button.button == SDL_BUTTON_RIGHT);
                }
            } else if (event.type == SDL_MOUSEMOTION) {
                if (event.motion.state & SDL_BUTTON(SDL_BUTTON_RIGHT)) {
                    dessiner_case(&appli, event.motion.x, event.motion.y, true);
                } else if ((event.motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) &&
                           (appli.outil == CELL_WALL || appli.outil == CELL_EMPTY)) {
                    dessiner_case(&appli, event.motion.x, event.motion.y, false);
                }
            }
        }
        animer_recherche(&appli);
        size_t longueur_chemin = 0;
        if (appli.nb_chemin == appli.result.path_length) {
            longueur_chemin = appli.result.path_length;
        }
        InfosAffichage infos;
        infos.outil = appli.outil;
        infos.pause = appli.pause;
        infos.hexa = appli.hexa;
        infos.delai = appli.delai;
        infos.nom_algo = noms_algos[appli.algo];
        infos.message = appli.message;
        infos.sorties = appli.sorties;
        infos.nb_explorees = appli.nb_explorees;
        infos.longueur_chemin = longueur_chemin;
        render_afficher(ecran, &appli.maze, appli.etat_cases, &infos);
        SDL_Delay(16);
    }
    solver_result_free(&appli.result);
    free(appli.etat_cases);
    free(appli.sorties);
    maze_destroy(&appli.maze);
    SDL_Quit();
    return EXIT_SUCCESS;
}
