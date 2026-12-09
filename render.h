#ifndef RENDER_H
#define RENDER_H

#include <SDL.h>
#include "maze.h"

enum {
    LARGEUR_FENETRE = 1100,
    HAUTEUR_FENETRE = 780,
    HAUT_GRILLE = 160      /* trois lignes de boutons au-dessus de la grille */
};

/* Valeurs du tableau etat_cases (une valeur par case). */
enum {
    ETAT_NORMAL = 0,
    ETAT_EXPLORE = 1,      /* case visitee par la recherche (bleu) */
    ETAT_CHEMIN = 2        /* case du chemin final (jaune) */
};

/* Position et taille de la grille dans la fenetre.
   En mode carre : chaque case est un carre de taille_case pixels.
   En mode hexagonal : chaque case tient dans un carre de taille_case,
   une ligne sur deux est decalee d'une demi-case vers la droite,
   et deux lignes sont espacees de pas_ligne (3/4 de la taille)
   pour que les pointes des hexagones s'emboitent. */
typedef struct {
    int x;
    int y;
    int taille_case;
    int pas_ligne;
    bool hexa;
} DispositionGrille;

typedef enum {
    ACTION_AUCUNE, ACTION_MUR, ACTION_GOMME, ACTION_DEPART, ACTION_ARRIVEE,
    ACTION_CHERCHER, ACTION_VIDER, ACTION_SAUVER, ACTION_CHARGER, ACTION_PAUSE,
    ACTION_PLUS_VITE, ACTION_MOINS_VITE, ACTION_ALGO, ACTION_GENERER,
    ACTION_ZONES, ACTION_HEXA, ACTION_TAILLE
} ActionInterface;

/* Tout ce que la fenetre doit afficher en plus de la grille. */
typedef struct {
    MazeCellType outil;        /* outil choisi (bouton en surbrillance) */
    bool pause;
    bool hexa;
    unsigned delai;            /* millisecondes entre deux etapes */
    const char *nom_algo;      /* "BFS", "DFS" ou "A*" */
    const char *message;
    const unsigned char *sorties; /* points de sortie des zones, ou NULL */
    size_t nb_explorees;
    size_t longueur_chemin;
} InfosAffichage;

DispositionGrille render_disposition(const Maze *maze, bool hexa);

/* Coin haut-gauche (px, py) de la case (x, y) a l'ecran. */
void render_position_case(const DispositionGrille *disposition,
                          size_t x, size_t y, int *px, int *py);

ActionInterface render_bouton(int x, int y);
void render_afficher(SDL_Surface *ecran, const Maze *maze,
                     const unsigned char *etat_cases, const InfosAffichage *infos);

#endif
