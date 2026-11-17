#include "render.h"

#include <ctype.h>
#include <stdio.h>

/* Une lettre occupe 5 colonnes et 7 lignes.
   Chaque nombre decrit une ligne : 14 = 01110, donc trois pixels allumes.
   Les lettres A a Z sont suivies des chiffres 0 a 9. */
static const unsigned char lettres[][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14}, {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}
};

static Uint32 couleur(SDL_Surface *ecran, unsigned r, unsigned g, unsigned b)
{
    return SDL_MapRGB(ecran->format, (Uint8)r, (Uint8)g, (Uint8)b);
}

static void rectangle(SDL_Surface *ecran, int x, int y, int w, int h, Uint32 teinte)
{
    SDL_Rect rect = {(Sint16)x, (Sint16)y, (Uint16)w, (Uint16)h};
    SDL_FillRect(ecran, &rect, teinte);
}

static void dessiner_texte(SDL_Surface *ecran, int x, int y, const char *chaine,
                          int echelle, Uint32 teinte)
{
    for (; *chaine; ++chaine, x += 6 * echelle) {
        int c = toupper((unsigned char)*chaine);
        int indice = -1;
        if (c >= 'A' && c <= 'Z') {
            indice = c - 'A';
        } else if (c >= '0' && c <= '9') {
            indice = 26 + c - '0';
        }

        if (indice >= 0) {
            for (int ligne = 0; ligne < 7; ++ligne) {
                for (int colonne = 0; colonne < 5; ++colonne) {
                    if (lettres[indice][ligne] & (1u << (4 - colonne))) {
                        rectangle(ecran, x + colonne * echelle, y + ligne * echelle,
                                  echelle, echelle, teinte);
                    }
                }
            }
        } else if (c == '-') {
            rectangle(ecran, x, y + 3 * echelle, 5 * echelle, echelle, teinte);
        } else if (c == '+') {
            rectangle(ecran, x, y + 3 * echelle, 5 * echelle, echelle, teinte);
            rectangle(ecran, x + 2 * echelle, y + echelle, echelle, 5 * echelle, teinte);
        } else if (c == ':') {
            rectangle(ecran, x + 2 * echelle, y + echelle, echelle, echelle, teinte);
            rectangle(ecran, x + 2 * echelle, y + 5 * echelle, echelle, echelle, teinte);
        } else if (c == '.') {
            rectangle(ecran, x + 2 * echelle, y + 6 * echelle, echelle, echelle, teinte);
        } else if (c == '/') {
            for (int i = 0; i < 5; ++i) {
                rectangle(ecran, x + (4 - i) * echelle, y + (i + 1) * echelle,
                          echelle, echelle, teinte);
            }
        }
    }
}

typedef struct {
    int x;
    int y;
    int largeur;
    const char *texte;
    ActionInterface action;
} Bouton;
static const Bouton boutons[] = {
    {16, 12, 132, "1 MUR", ACTION_MUR},
    {156, 12, 132, "2 GOMME", ACTION_GOMME},
    {296, 12, 144, "3 DEPART", ACTION_DEPART},
    {448, 12, 156, "4 ARRIVEE", ACTION_ARRIVEE},
    {16, 58, 132, "B BFS", ACTION_CHERCHER},
    {156, 58, 144, "R VIDER", ACTION_VIDER},
    {308, 58, 156, "F5 SAUVER", ACTION_SAUVER},
    {472, 58, 168, "F9 CHARGER", ACTION_CHARGER},
    {648, 58, 192, "ESPACE PAUSE", ACTION_PAUSE}
};

DispositionGrille render_disposition(const Maze *maze)
{
    int taille_largeur = (LARGEUR_FENETRE - 32) / (int)maze->width;
    int taille_hauteur = (HAUTEUR_FENETRE - HAUT_GRILLE - 110) / (int)maze->height;
    int taille_case = taille_largeur;

    /* La grille doit tenir dans la fenetre dans les deux directions. */
    if (taille_hauteur < taille_case) {
        taille_case = taille_hauteur;
    }
    if (taille_case > 30) {
        taille_case = 30;
    }
    if (taille_case < 1) {
        taille_case = 1;
    }

    DispositionGrille disposition;
    disposition.x = (LARGEUR_FENETRE - (int)maze->width * taille_case) / 2;
    disposition.y = HAUT_GRILLE;
    disposition.taille_case = taille_case;
    return disposition;
}

ActionInterface render_bouton(int x, int y)
{
    for (size_t i = 0; i < sizeof(boutons) / sizeof(boutons[0]); ++i) {
        const Bouton *bouton = &boutons[i];
        if (x >= bouton->x && x < bouton->x + bouton->largeur &&
            y >= bouton->y && y < bouton->y + 36) {
            return bouton->action;
        }
    }
    return ACTION_AUCUNE;
}

void render_afficher(SDL_Surface *ecran, const Maze *maze,
                     const unsigned char *etat_cases, MazeCellType outil,
                     bool pause, unsigned delai, const char *message,
                     size_t nb_explorees, size_t longueur_chemin)
{
    Uint32 blanc = couleur(ecran, 235, 240, 249);
    Uint32 fond = couleur(ecran, 20, 27, 41);
    SDL_FillRect(ecran, NULL, fond);
    for (size_t i = 0; i < sizeof(boutons) / sizeof(boutons[0]); ++i) {
        const Bouton *b = &boutons[i];
        bool active = (b->action == ACTION_MUR && outil == CELL_WALL) ||
                      (b->action == ACTION_GOMME && outil == CELL_EMPTY) ||
                      (b->action == ACTION_DEPART && outil == CELL_START) ||
                      (b->action == ACTION_ARRIVEE && outil == CELL_EXIT) ||
                      (b->action == ACTION_PAUSE && pause);
        rectangle(ecran, b->x, b->y, b->largeur, 36,
            active ? couleur(ecran, 41, 110, 190) : couleur(ecran, 45, 57, 77));
        dessiner_texte(ecran, b->x + 9, b->y + 11, b->texte, 2, blanc);
    }
    char info[100];
    snprintf(info, sizeof(info), "DELAI %u MS  +/- VITESSE", delai);
    dessiner_texte(ecran, 630, 24, info, 2, blanc);

    DispositionGrille disposition = render_disposition(maze);
    Uint32 couleurs[] = {couleur(ecran, 225, 231, 240), couleur(ecran, 43, 53, 70),
                       couleur(ecran, 43, 195, 130), couleur(ecran, 244, 114, 94)};
    for (size_t y = 0; y < maze->height; ++y) {
        for (size_t x = 0; x < maze->width; ++x) {
            size_t indice = y * maze->width + x;
            MazeCellType type = maze->cells[indice].type;
            Uint32 teinte = couleurs[type];
            if (type == CELL_EMPTY && etat_cases[indice] == 1) {
                teinte = couleur(ecran, 88, 162, 221);
            }
            if (type == CELL_EMPTY && etat_cases[indice] == 2) {
                teinte = couleur(ecran, 255, 211, 85);
            }
            int px = disposition.x + (int)x * disposition.taille_case;
            int py = disposition.y + (int)y * disposition.taille_case;
            int taille = disposition.taille_case > 2 ? disposition.taille_case - 1 : disposition.taille_case;
            rectangle(ecran, px, py, taille, taille, teinte);
            if (disposition.taille_case >= 12 && (type == CELL_START || type == CELL_EXIT)) {
                dessiner_texte(ecran, px + (taille - 5) / 2, py + (taille - 7) / 2,
                     type == CELL_START ? "S" : "E", 1, fond);
            }
        }
    }
    dessiner_texte(ecran, 16, HAUTEUR_FENETRE - 88, message, 1, blanc);
    size_t deplacements = 0;
    if (longueur_chemin > 0) {
        deplacements = longueur_chemin - 1;
    }
    snprintf(info, sizeof(info), "EXPLOREES %zu  CHEMIN %zu CASES  DEPLACEMENTS %zu",
             nb_explorees, longueur_chemin, deplacements);
    dessiner_texte(ecran, 16, HAUTEUR_FENETRE - 66, info, 2, blanc);
    dessiner_texte(ecran, 16, HAUTEUR_FENETRE - 36,
         "CLIC GAUCHE DESSINER  CLIC DROIT EFFACER  BLEU EXPLORE  JAUNE CHEMIN  ECHAP QUITTER",
         1, blanc);
    SDL_Flip(ecran);
}
