#include "render.h"

#include <ctype.h>
#include <stdio.h>
#include <SDL_gfxPrimitives.h>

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
        } else if (c == '\'') {
            rectangle(ecran, x + 2 * echelle, y, echelle, 2 * echelle, teinte);
        } else if (c == '*') {
            /* Petite etoile pour "A*" : une croix et un trait horizontal. */
            for (int i = 0; i < 5; ++i) {
                rectangle(ecran, x + i * echelle, y + (i + 1) * echelle,
                          echelle, echelle, teinte);
                rectangle(ecran, x + (4 - i) * echelle, y + (i + 1) * echelle,
                          echelle, echelle, teinte);
            }
            rectangle(ecran, x, y + 3 * echelle, 5 * echelle, echelle, teinte);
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
/* Hauteur commune a tous les boutons. */
#define HAUTEUR_BOUTON 36

/* Trois lignes de boutons : edition et vitesse, recherche et fichiers,
   puis generation et options d'affichage. Le texte des boutons
   ALGO et TAILLE est complete a l'affichage (algo choisi, taille). */
static const Bouton boutons[] = {
    {16, 12, 132, "1 MUR", ACTION_MUR},
    {156, 12, 132, "2 GOMME", ACTION_GOMME},
    {296, 12, 144, "3 DEPART", ACTION_DEPART},
    {448, 12, 156, "4 ARRIVEE", ACTION_ARRIVEE},
    {624, 12, 96, "- LENT", ACTION_MOINS_VITE},
    {728, 12, 96, "+ VITE", ACTION_PLUS_VITE},
    {16, 58, 132, "B LANCER", ACTION_CHERCHER},
    {156, 58, 144, "R VIDER", ACTION_VIDER},
    {308, 58, 156, "F5 SAUVER", ACTION_SAUVER},
    {472, 58, 168, "F9 CHARGER", ACTION_CHARGER},
    {648, 58, 192, "ESPACE PAUSE", ACTION_PAUSE},
    {16, 104, 168, "A ALGO", ACTION_ALGO},
    {192, 104, 140, "G GENERER", ACTION_GENERER},
    {340, 104, 112, "Z ZONES", ACTION_ZONES},
    {460, 104, 100, "H HEXA", ACTION_HEXA},
    {568, 104, 216, "T TAILLE", ACTION_TAILLE}
};

DispositionGrille render_disposition(const Maze *maze, bool hexa)
{
    int place_largeur = LARGEUR_FENETRE - 32;
    int place_hauteur = HAUTEUR_FENETRE - HAUT_GRILLE - 110;
    int largeur = (int)maze->width;
    int hauteur = (int)maze->height;
    int taille_largeur;
    int taille_hauteur;

    if (hexa) {
        /* Largeur totale : largeur + 1/2 case (lignes decalees).
           Hauteur totale : (hauteur - 1) * 3/4 de case + 1 case. */
        taille_largeur = 2 * place_largeur / (2 * largeur + 1);
        taille_hauteur = 4 * place_hauteur / (3 * (hauteur - 1) + 4);
    } else {
        taille_largeur = place_largeur / largeur;
        taille_hauteur = place_hauteur / hauteur;
    }

    /* La grille doit tenir dans la fenetre dans les deux directions. */
    int taille_case = taille_largeur;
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
    disposition.hexa = hexa;
    disposition.taille_case = taille_case;
    disposition.pas_ligne = hexa ? taille_case * 3 / 4 : taille_case;
    if (disposition.pas_ligne < 1) {
        disposition.pas_ligne = 1;
    }
    int largeur_grille = largeur * taille_case;
    if (hexa) {
        largeur_grille += taille_case / 2;
    }
    disposition.x = (LARGEUR_FENETRE - largeur_grille) / 2;
    disposition.y = HAUT_GRILLE;
    return disposition;
}

void render_position_case(const DispositionGrille *disposition,
                          size_t x, size_t y, int *px, int *py)
{
    *px = disposition->x + (int)x * disposition->taille_case;
    *py = disposition->y + (int)y * disposition->pas_ligne;
    /* En hexagonal, les lignes impaires sont decalees d'une demi-case. */
    if (disposition->hexa && y % 2 == 1) {
        *px += disposition->taille_case / 2;
    }
}

ActionInterface render_bouton(int x, int y)
{
    for (size_t i = 0; i < sizeof(boutons) / sizeof(boutons[0]); ++i) {
        const Bouton *bouton = &boutons[i];
        if (x >= bouton->x && x < bouton->x + bouton->largeur &&
            y >= bouton->y && y < bouton->y + HAUTEUR_BOUTON) {
            return bouton->action;
        }
    }
    return ACTION_AUCUNE;
}

/* Dessine un hexagone "pointe en haut" dans le carre (px, py, taille).
   On donne ses 6 sommets a filledPolygonRGBA (SDL_gfx), dans l'ordre :
   pointe du haut, cote droit (2 sommets), pointe du bas, cote gauche.
   Les pointes occupent le quart du haut et le quart du bas du carre. */
static void hexagone(SDL_Surface *ecran, int px, int py, int taille, Uint32 teinte)
{
    int fin = taille - 1;        /* dernier pixel du carre */
    int quart = taille / 4;
    Sint16 xs[6] = {px + fin / 2, px + fin, px + fin,
                    px + fin / 2, px, px};
    Sint16 ys[6] = {py, py + quart, py + fin - quart,
                    py + fin, py + fin - quart, py + quart};

    /* filledPolygonRGBA veut les composantes rouge, vert, bleu :
       SDL_GetRGB les retrouve a partir de la couleur. */
    Uint8 r;
    Uint8 g;
    Uint8 b;
    SDL_GetRGB(teinte, ecran->format, &r, &g, &b);
    filledPolygonRGBA(ecran, xs, ys, 6, r, g, b, 255);
}

static void dessiner_boutons(SDL_Surface *ecran, const Maze *maze,
                             const InfosAffichage *infos, Uint32 blanc)
{
    for (size_t i = 0; i < sizeof(boutons) / sizeof(boutons[0]); ++i) {
        const Bouton *b = &boutons[i];
        bool active = (b->action == ACTION_MUR && infos->outil == CELL_WALL) ||
                      (b->action == ACTION_GOMME && infos->outil == CELL_EMPTY) ||
                      (b->action == ACTION_DEPART && infos->outil == CELL_START) ||
                      (b->action == ACTION_ARRIVEE && infos->outil == CELL_EXIT) ||
                      (b->action == ACTION_PAUSE && infos->pause) ||
                      (b->action == ACTION_HEXA && infos->hexa);
        rectangle(ecran, b->x, b->y, b->largeur, HAUTEUR_BOUTON,
            active ? couleur(ecran, 41, 110, 190) : couleur(ecran, 45, 57, 77));

        /* Texte du bouton, complete pour ALGO et TAILLE. */
        char texte[40];
        if (b->action == ACTION_ALGO) {
            snprintf(texte, sizeof(texte), "%s %s", b->texte, infos->nom_algo);
        } else if (b->action == ACTION_TAILLE) {
            snprintf(texte, sizeof(texte), "%s %zuX%zu", b->texte,
                     maze->width, maze->height);
        } else {
            snprintf(texte, sizeof(texte), "%s", b->texte);
        }
        dessiner_texte(ecran, b->x + 9, b->y + 11, texte, 2, blanc);
    }
}

void render_afficher(SDL_Surface *ecran, const Maze *maze,
                     const unsigned char *etat_cases, const InfosAffichage *infos)
{
    Uint32 blanc = couleur(ecran, 235, 240, 249);
    Uint32 fond = couleur(ecran, 20, 27, 41);
    SDL_FillRect(ecran, NULL, fond);
    dessiner_boutons(ecran, maze, infos, blanc);

    char info[100];
    snprintf(info, sizeof(info), "DELAI %u MS", infos->delai);
    dessiner_texte(ecran, 840, 24, info, 2, blanc);

    /* Couleurs indexees par le type de case : vide, mur, depart, arrivee. */
    DispositionGrille disposition = render_disposition(maze, infos->hexa);
    Uint32 couleurs[] = {couleur(ecran, 225, 231, 240), couleur(ecran, 43, 53, 70),
                       couleur(ecran, 43, 195, 130), couleur(ecran, 244, 114, 94)};
    Uint32 bleu = couleur(ecran, 88, 162, 221);
    Uint32 jaune = couleur(ecran, 255, 211, 85);
    Uint32 violet = couleur(ecran, 170, 120, 230);
    int taille = disposition.taille_case > 2 ? disposition.taille_case - 1 : disposition.taille_case;

    for (size_t y = 0; y < maze->height; ++y) {
        for (size_t x = 0; x < maze->width; ++x) {
            size_t indice = y * maze->width + x;
            MazeCellType type = maze->cells[indice].type;
            Uint32 teinte = couleurs[type];
            if (type == CELL_EMPTY) {
                /* Le chemin et l'exploration passent devant les sorties. */
                if (etat_cases[indice] == ETAT_CHEMIN) {
                    teinte = jaune;
                } else if (etat_cases[indice] == ETAT_EXPLORE) {
                    teinte = bleu;
                } else if (infos->sorties != NULL && infos->sorties[indice] != 0) {
                    teinte = violet;
                }
            }

            int px;
            int py;
            render_position_case(&disposition, x, y, &px, &py);
            if (disposition.hexa) {
                hexagone(ecran, px, py, taille, teinte);
            } else {
                rectangle(ecran, px, py, taille, taille, teinte);
            }
            if (disposition.taille_case >= 12 && (type == CELL_START || type == CELL_EXIT)) {
                dessiner_texte(ecran, px + (taille - 5) / 2, py + (taille - 7) / 2,
                     type == CELL_START ? "S" : "E", 1, fond);
            }
        }
    }

    dessiner_texte(ecran, 16, HAUTEUR_FENETRE - 88, infos->message, 1, blanc);
    size_t deplacements = 0;
    if (infos->longueur_chemin > 0) {
        deplacements = infos->longueur_chemin - 1;
    }
    snprintf(info, sizeof(info), "%s  EXPLOREES %zu  CHEMIN %zu CASES  DEPLACEMENTS %zu",
             infos->nom_algo, infos->nb_explorees, infos->longueur_chemin, deplacements);
    dessiner_texte(ecran, 16, HAUTEUR_FENETRE - 66, info, 2, blanc);
    dessiner_texte(ecran, 16, HAUTEUR_FENETRE - 36,
         "CLIC GAUCHE DESSINER  CLIC DROIT EFFACER  BLEU EXPLORE  JAUNE CHEMIN  "
         "VIOLET SORTIE DE ZONE  ECHAP QUITTER",
         1, blanc);
    SDL_Flip(ecran);
}
