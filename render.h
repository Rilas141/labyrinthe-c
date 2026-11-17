#ifndef RENDER_H
#define RENDER_H

#include <SDL.h>
#include "maze.h"

enum {
    LARGEUR_FENETRE = 1100,
    HAUTEUR_FENETRE = 780,
    HAUT_GRILLE = 120
};

typedef struct {
    int x;
    int y;
    int taille_case;
} DispositionGrille;

typedef enum {
    ACTION_AUCUNE, ACTION_MUR, ACTION_GOMME, ACTION_DEPART, ACTION_ARRIVEE,
    ACTION_CHERCHER, ACTION_VIDER, ACTION_SAUVER, ACTION_CHARGER, ACTION_PAUSE
} ActionInterface;

DispositionGrille render_disposition(const Maze *maze);
ActionInterface render_bouton(int x, int y);
void render_afficher(SDL_Surface *ecran, const Maze *maze,
                     const unsigned char *etat_cases, MazeCellType outil,
                     bool pause, unsigned delai, const char *message,
                     size_t nb_explorees, size_t longueur_chemin);

#endif
