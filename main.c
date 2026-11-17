#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "editor.h"
#include "maze_io.h"
#include "render.h"
#include "solver.h"

typedef struct {
    Maze maze;
    SolverResult result;
    unsigned char *etat_cases; /* 0 normal, 1 explore, 2 chemin. */
    size_t nb_explorees;
    size_t nb_chemin;
    MazeCellType outil;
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
    memset(appli->etat_cases, 0, appli->maze.width * appli->maze.height);
    appli->nb_explorees = 0;
    appli->nb_chemin = 0;
    appli->animation = false;
    appli->pause = false;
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
            effacer_recherche(appli);
            if (!solver_bfs(&appli->maze, &appli->result)) {
                changer_message(appli, "Recherche impossible. Placez un depart S et une arrivee E.");
            } else {
                appli->animation = true;
                appli->derniere_etape = SDL_GetTicks();
                changer_message(appli, "Recherche BFS : exploration en bleu, puis chemin en jaune.");
            }
            break;
        case ACTION_VIDER:
            effacer_recherche(appli);
            for (size_t i = 0; i < appli->maze.width * appli->maze.height; ++i) {
                appli->maze.cells[i].type = CELL_EMPTY;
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
            unsigned char *etat_cases = calloc(labyrinthe_charge.width * labyrinthe_charge.height,
                                               sizeof(*etat_cases));
            if (etat_cases == NULL) {
                maze_destroy(&labyrinthe_charge);
                changer_message(appli, "Memoire insuffisante. La grille actuelle est conservee.");
                break;
            }
            effacer_recherche(appli);
            maze_destroy(&appli->maze);
            free(appli->etat_cases);
            appli->maze = labyrinthe_charge;
            appli->etat_cases = etat_cases;
            changer_message(appli, "Labyrinthe charge. Vous pouvez le modifier ou lancer BFS.");
            break;
        }
        case ACTION_PAUSE:
            if (appli->animation) {
                appli->pause = !appli->pause;
                appli->derniere_etape = SDL_GetTicks();
            }
            break;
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
            if (appli->delai > 5) {
                appli->delai -= 5;
            } else {
                appli->delai = 1;
            }
            break;
        case SDLK_MINUS:
        case SDLK_KP_MINUS:
            appli->delai += 5;
            if (appli->delai > 200) {
                appli->delai = 200;
            }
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

    if (editor_modifier_case(&appli->maze, x, y, type)) {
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
            appli->etat_cases[indice] = 1;
        } else if (appli->nb_chemin < appli->result.path_length) {
            size_t indice = appli->result.path[appli->nb_chemin++];
            appli->etat_cases[indice] = 2;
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
    appli.etat_cases = calloc(appli.maze.width * appli.maze.height,
                              sizeof(*appli.etat_cases));
    if (appli.etat_cases == NULL) {
        maze_destroy(&appli.maze);
        return EXIT_FAILURE;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init : %s\n", SDL_GetError());
        free(appli.etat_cases);
        maze_destroy(&appli.maze);
        return EXIT_FAILURE;
    }
    SDL_Surface *ecran = SDL_SetVideoMode(LARGEUR_FENETRE, HAUTEUR_FENETRE, 32, SDL_SWSURFACE);
    if (ecran == NULL) {
        fprintf(stderr, "SDL_SetVideoMode : %s\n", SDL_GetError());
        SDL_Quit();
        free(appli.etat_cases);
        maze_destroy(&appli.maze);
        return EXIT_FAILURE;
    }
    SDL_WM_SetCaption("Labyrinthe - prototype SDL 1.2 - Ghilas et Fathnel", NULL);
    changer_message(&appli, "Choisissez un outil, dessinez, placez S et E, puis cliquez B BFS.");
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
        render_afficher(ecran, &appli.maze, appli.etat_cases, appli.outil, appli.pause,
                        appli.delai, appli.message, appli.nb_explorees, longueur_chemin);
        SDL_Delay(16);
    }
    solver_result_free(&appli.result);
    free(appli.etat_cases);
    maze_destroy(&appli.maze);
    SDL_Quit();
    return EXIT_SUCCESS;
}
