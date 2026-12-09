# Labyrinthe - recherche de chemin (SDL 1.2)

Projet en C : editeur a la souris, recherche de chemin animee, sauvegarde et
chargement d'un labyrinthe au format texte.

- Prototype : editeur, BFS anime, sauvegarde et chargement.
- Rendu final : structures de donnees generiques (pile, file, tas), recherches
  DFS et A*, comparaison des trois algorithmes.

## Organisation

- `maze.c/h` : structure du labyrinthe et acces aux voisins.
- `solver.c/h` : moteur BFS, ordre de visite et reconstruction du chemin.
- `maze_io.c/h` : sauvegarde et chargement.
- `test_solver.c` : tests du moteur fournis sur la branche moteur-bfs.
- `render.c/h` : affichage SDL, boutons, grille et couleurs.
- `editor.c/h` : conversion des clics en cases (carrees ou hexagonales) et edition.
- `generator.c/h` : generation automatique (Kruskal + Union-Find, zones).
- `test_generator.c` : tests de la generation.
- `main.c` : boucle des evenements, animation et integration des modules.
- `Makefile` : compilation de l'application et des tests.

Rendu final :

- `structures.c/h` : pile, file et tas generiques (`void *` et taille des elements).
- `solver_dfs.c` : recherche en profondeur (DFS) avec la pile generique,
  et reconstruction du chemin commune a DFS et A*.
- `solver_astar.c` : recherche A* avec le tas generique.
- `compare.c` : programme de comparaison des trois algorithmes.
- `test_p2.c` : tests des structures generiques, de DFS et de A*.
- `exemples/grand.txt` : grande grille ouverte pour la comparaison.

## Moteur (Fathnel)

### Representation de la grille

Chaque case a un indice unique : `indice = y * largeur + x`.
On retrouve la position avec `x = indice % largeur` et `y = indice / largeur`.
`maze_neighbors` renvoie les voisins accessibles, dans l'ordre droite, bas,
gauche, haut, sans sortir de la grille et sans les murs.

### Format du fichier de sauvegarde

Fichier texte lisible :

- premiere ligne : la largeur et la hauteur (par exemple `7 5`) ;
- puis une ligne par rangee de la grille, un caractere par case :
  `#` mur, `.` case vide, `S` depart, `E` arrivee.

`maze_save` ecrit ce format. `maze_load` lit la taille, cree la grille avec
`maze_init`, puis lit chaque case ; il renvoie `false` si un caractere est
inconnu ou si le fichier est incomplet.

### Recherche en largeur (BFS)

1. `solver_bfs` cherche S et E dans la grille. S'il en manque un, il renvoie `false`.
2. On met S dans une file (tableau avec un indice de tete et un indice de queue)
   et on le marque comme visite.
3. Tant que la file n'est pas vide : on retire la premiere case, on l'ajoute a
   `explored`, puis on ajoute a la file ses voisins pas encore visites, en notant
   dans `parent` la case d'ou l'on vient.
4. Quand on atteint E, on remonte les parents de E jusqu'a S pour reconstruire
   le chemin, range ensuite de S vers E dans `path`.

La file traite les cases par distance croissante depuis S : le premier chemin
trouve est donc toujours le plus court. A longueur egale, l'ordre des voisins
(droite, bas, gauche, haut) decide du chemin choisi.

Le resultat (`SolverResult`) contient :

- `explored` / `explored_count` : les cases dans l'ordre de visite (affichees en bleu) ;
- `path` / `path_length` : le chemin, S et E compris (affiche en jaune).
  `path_length` vaut 0 s'il n'y a pas de chemin.

`solver_result_free` libere ces deux tableaux.

### Structures generiques (rendu final)

La pile, la file et le tas ne connaissent pas le type de leurs elements :
ils stockent un bloc d'octets et la taille d'un element (`taille_element`).
Un element est copie avec `memcpy`, et l'adresse de l'element `i` vaut
`donnees + i * taille_element` (calcul fait sur un `unsigned char *`, car on
ne peut pas faire d'arithmetique sur un `void *`). Le bloc s'agrandit avec
`realloc` quand il est plein.

- Pile : dernier entre, premier sorti (`pile_empiler`, `pile_depiler`).
- File : premier entre, premier sorti (`file_enfiler`, `file_defiler`), avec
  un indice de tete (lecture) et un indice de queue (ecriture).
- Tas minimum : le plus petit element est toujours a l'indice 0. Pour la case
  `i`, le parent est en `(i - 1) / 2` et les enfants en `2i + 1` et `2i + 2`.
  `tas_inserer` place l'element a la fin puis le fait remonter ;
  `tas_extraire` sort la racine, met le dernier element a sa place puis le
  fait descendre. Le tas recoit une fonction de comparaison (pointeur de
  fonction), ce qui lui permet de ranger n'importe quel type.

La file generique est ecrite et testee, mais le BFS du prototype garde sa file
d'origine (un tableau de `size_t`), qui fonctionnait deja.

### Recherche en profondeur (DFS)

Meme principe que BFS, avec une pile a la place de la file : la case la plus
recente sort en premier, donc la recherche s'enfonce dans un couloir jusqu'au
bout avant de revenir en arriere. Une case est marquee visitee quand elle sort
de la pile (une meme case peut etre empilee plusieurs fois). DFS trouve un
chemin s'il en existe un, mais pas forcement le plus court.

### Recherche A*

A chaque tour, A* sort du tas la case qui a le plus petit `f = g + h` :

- `g` : nombre de pas depuis S ;
- `h` : distance de Manhattan jusqu'a E, `|x1 - x2| + |y1 - y2|`.

Comme on ne se deplace qu'horizontalement ou verticalement, `h` ne surestime
jamais la vraie distance : A* trouve toujours le plus court chemin, comme BFS,
en explorant en general moins de cases, car il se dirige vers l'arrivee.

Les trois fonctions `solver_bfs`, `solver_dfs` et `solver_astar` ont la meme
signature et remplissent le meme `SolverResult` : l'interface peut afficher
l'une ou l'autre de la meme facon.

### Comparaison des algorithmes

`compare` lance les trois algorithmes sur chaque labyrinthe (ranges dans un
tableau de pointeurs de fonctions) et affiche le nombre de cases explorees,
la longueur du chemin et le temps moyen sur 100 000 executions.

Resultats sous MSYS2 MINGW64 (les temps dependent de la machine) :

| Labyrinthe | Algo | Cases explorees | Chemin | Temps (us) |
|---|---|---:|---:|---:|
| simple.txt | BFS | 8 | 5 | 0.19 |
| simple.txt | DFS | 9 | 9 | 0.31 |
| simple.txt | A* | 5 | 5 | 0.32 |
| demo.txt | BFS | 41 | 27 | 0.54 |
| demo.txt | DFS | 27 | 27 | 0.61 |
| demo.txt | A* | 37 | 27 | 0.80 |
| sans_chemin.txt | BFS | 9 | aucun | 0.18 |
| sans_chemin.txt | DFS | 9 | aucun | 0.29 |
| sans_chemin.txt | A* | 9 | aucun | 0.32 |
| grand.txt | BFS | 668 | 57 | 4.63 |
| grand.txt | DFS | 678 | 579 | 11.80 |
| grand.txt | A* | 444 | 57 | 21.07 |

Ce que montre `grand.txt` :

- BFS et A* trouvent le plus court chemin (57 cases) ; DFS trouve un chemin
  dix fois plus long (579 cases).
- A* explore un tiers de cases en moins que BFS (444 contre 668).
- A* est pourtant plus lent sur ces grilles : chaque case coute plus cher
  (remontee et descente dans le tas, calcul de `h`). L'avantage d'A* grandit
  avec la taille du labyrinthe.

## Interface (Ghilas)

### Generation automatique : Kruskal + Union-Find (`generator.c`)

1. Toute la grille devient mur, puis on creuse les "salles" : les cases dont
   x et y sont impairs. Une grille impaire (31 x 21) est ideale.
2. On liste les murs qui separent deux salles voisines (a droite et en
   dessous), puis on les melange (melange de Fisher-Yates).
3. Pour chaque mur, dans cet ordre : si les deux salles ne sont pas encore
   reliees, on casse le mur et on fusionne leurs ensembles.
4. Pour savoir si deux salles sont deja reliees, on utilise l'Union-Find :
   un tableau `parent`, chaque salle remonte de parent en parent jusqu'a sa
   racine (`uf_trouver`), deux salles reliees ont la meme racine. Pour
   fusionner deux ensembles (`uf_unir`), on accroche une racine sous l'autre.
5. Resultat : un labyrinthe "parfait", un seul chemin entre deux salles,
   aucune zone fermee. S est place en haut a gauche, E en bas a droite.

### Zones avec points de sortie

La grille est decoupee en rectangles (2 x 2 pour 31 x 21, jusqu'a 4 x 4).
Chaque mur sait s'il est sur une frontiere entre deux zones. Kruskal se
fait en deux boucles avec le meme Union-Find :

- premiere boucle : on ne casse que les murs a l'interieur des zones,
  chaque zone devient un petit labyrinthe a elle ;
- deuxieme boucle : on casse les murs de frontiere qui relient deux
  ensembles differents. Ce sont les points de sortie (en violet). Il y en a
  exactement nombre de zones - 1 et tout le labyrinthe reste relie.

La meme graine donne toujours le meme labyrinthe.

### Cellules hexagonales (affichage)

Une ligne sur deux est decalee d'une demi-case vers la droite, et deux
lignes sont espacees de 3/4 de case pour que les pointes s'emboitent.
`hexagone()` calcule les 6 sommets de l'hexagone et le dessine avec
`filledPolygonRGBA` de SDL_gfx (vu en cours). Pour un clic, `editor.c`
estime la ligne et la colonne, puis garde la case dont le centre est le
plus proche.

Les voisins hexagonaux (6 au lieu de 4) n'ont pas ete realises dans
`maze_neighbors` : en mode hexagonal, la recherche utilise toujours les
4 voisins de la grille carree. Avec ce decalage (lignes impaires decalees a
droite), les voisins de (x, y) seraient (x-1, y) et (x+1, y), puis, sur les
lignes y-1 et y+1 : (x-1) et x si y est pair, x et (x+1) si y est impair.

### Barre d'outils

Trois lignes de boutons : outils et vitesse, recherche et fichiers, puis
algorithme, generation, zones, hexagones et taille. Le bouton ALGO fait
defiler BFS, DFS et A* ; les trois sont branches dans `lancer_recherche()`
de `main.c`.

## MSYS2 UCRT64

```bash
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL mingw-w64-ucrt-x86_64-SDL_gfx
make
./labyrinthe.exe exemples/demo.txt
make test
```

## Ubuntu

```bash
sudo apt update
sudo apt install build-essential libsdl1.2-dev libsdl-gfx1.2-dev valgrind
make
./labyrinthe exemples/demo.txt
make test
make valgrind
```

## Utilisation

| Commande | Action |
|---|---|
| Boutons 1 a 4 | Mur, gomme, depart S, arrivee E |
| Clic gauche maintenu | Dessiner ou effacer |
| Clic droit | Effacer une case |
| B | Lancer la recherche : exploration bleue, chemin jaune |
| A | Changer d'algorithme (BFS, DFS, A*) |
| G | Generer un labyrinthe (Kruskal) |
| Z | Generer un labyrinthe en zones (sorties en violet) |
| H | Affichage carre / hexagonal |
| T | Changer la taille de la grille (15x11 a 101x69) |
| Espace | Pause / reprise de l'animation |
| + / - | Accelerer / ralentir |
| R | Vider la grille |
| F5 | Sauvegarder dans labyrinthe.txt |
| F9 | Charger labyrinthe.txt |
| Echap | Quitter |

Le fichier de sauvegarde est cree dans le dossier de lancement.
F5 remplace une sauvegarde existante. Pour conserver plusieurs grilles,
copier ou renommer le fichier entre deux sauvegardes.

## Verification

Commencer par `./labyrinthe.exe exemples/simple.txt` : S et E sont sur
la meme ligne, le chemin attendu fait 5 cases, soit 4 deplacements.

Tester l'exemple `exemples/demo.txt`, puis `exemples/sans_chemin.txt`.
Verifier ensuite l'edition, le deplacement de S/E, la pause et F5/F9.
La compilation complete avec SDL 1.2 et le moteur d'origine a ete verifiee
sous Windows avec GCC, sans avertissement (-Wall -Wextra -Wpedantic -Werror).
Des essais manuels sous Windows ont porte sur l'edition, une recherche
bloquee et le rechargement de la grille. Refaire ces essais apres modification.
La verification sous Ubuntu et Valgrind reste a effectuer.

Tests et comparaison du rendu final (sans SDL) :

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -I. maze.c maze_io.c solver.c structures.c solver_dfs.c solver_astar.c test_p2.c -o test_p2
./test_p2
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -I. maze.c maze_io.c solver.c structures.c solver_dfs.c solver_astar.c compare.c -o compare
./compare
```

`test_p2` verifie la pile, la file, le tas, les trois algorithmes sur
`demo.txt` (chemin de S a E, A* aussi court que BFS, DFS jamais plus court)
et DFS et A* sur `sans_chemin.txt`. Resultat sous MSYS2 MINGW64 :
5 / 5 tests OK, compilation sans avertissement.

Le Makefile lance les tests d'origine du moteur. Leur programme affiche
OK ou ECHEC pour chaque scenario ; verifier ces messages dans le terminal.

Verification par Fathnel sous MSYS2 MINGW64 (gcc 15.2, SDL 1.2.16) :
compilation sans avertissement, `make test` avec les 4 tests OK
(chemin normal, sans chemin, depart colle a l'arrivee, sauvegarde/chargement),
essais dans l'application d'une recherche avec chemin (7 cases, 6 deplacements,
le plus court possible), d'une recherche sans chemin, de la pause de
l'animation (Espace) et de la sauvegarde puis du rechargement de la grille
(F5, R, F9).

## Perimetre

Realise pour le rendu final cote moteur : structures generiques (pile, file,
tas), DFS, A*, comparaison des algorithmes et tests.

Realise cote interface (Ghilas) : generation Kruskal + Union-Find, zones
avec points de sortie, barre d'outils complete, affichage hexagonal.

Non realise cote moteur : voisins hexagonaux, portes et cles, extensions
chargees en bibliotheques dynamiques.

References d'installation et API :
- https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-SDL
- https://packages.ubuntu.com/libsdl1.2-dev
- https://www.libsdl.org/release/SDL-1.2.15/docs/html/sdlpollevent.html

## Rapport

### Depot git

https://github.com/Rilas141/labyrinthe-c

Chacun a commite son propre travail avec son compte : l'historique (`git log`)
montre qui a fait quoi, branche par branche.

### Organisation et planning

La roadmap (rendue le 21/10) classait les fonctionnalites en trois niveaux :
P1 pour le prototype du 18/11, P2 pour le rendu final du 09/12, P3 si le temps
le permettait. Le projet a ete coupe en deux parties pour que chacun puisse
presenter son propre code : Fathnel le moteur (structure du labyrinthe,
recherches, sauvegarde), Ghilas l'interface (fenetre SDL, affichage, editeur,
generation). `maze.h` a ete ecrit en premier, ensemble : une fois fixe, chacun
pouvait avancer sans attendre l'autre.

| Etape | Branche | Auteur | Fusion dans `main` |
|---|---|---|---|
| Structure du labyrinthe (`maze.h`, `maze.c`) | `main` | Ghilas, avec Fathnel | 01/11 |
| Moteur du prototype : voisins, BFS, sauvegarde, tests | `moteur-bfs` | Fathnel | 17/11 (PR #1) |
| Interface du prototype : fenetre, editeur, animation | `interface-sdl` | Ghilas | 17/11 (PR #1) |
| Moteur final : pile, file, tas, DFS, A*, comparaison | `moteur-p2` | Fathnel | 09/12 (PR #2) |
| Interface finale : generation, zones, hexagones, barre d'outils | `version-finale` | Ghilas | 09/12 (PR #2) |

Le planning du prototype a ete tenu. Celui du rendu final a glisse : les
fonctionnalites P2 prevues entre le 19/11 et le 02/12 ont ete realisees les
08 et 09/12, a cause des autres controles de la periode (CC de C, d'algorithmique,
de securite et de Go). Les deux parties ont donc ete assemblees le jour du rendu.

### Objectifs de la roadmap

| Fonctionnalite | Priorite | Qui | Etat |
|---|---|---|---|
| Fenetre SDL, affichage de la grille, editeur a la souris | P1 | Ghilas | fait |
| Structure du labyrinthe et acces aux voisins | P1 | Fathnel | fait |
| BFS avec cases explorees et chemin | P1 | Fathnel | fait |
| Sauvegarde et chargement (fichier texte) | P1 | Fathnel | fait |
| Makefile, README, MSYS2 et Ubuntu | P1 | les deux | fait |
| Barre d'outils | P2 | Ghilas | fait |
| Pile, file et tas generiques (`void *`, pointeurs de fonctions) | P2 | Fathnel | fait |
| DFS et A* | P2 | Fathnel | fait |
| Comparaison des algorithmes | P2 | Fathnel | fait |
| Generation Kruskal + Union-Find, zones avec sorties | P2 | Ghilas | fait |
| Cellules hexagonales | P2 | Ghilas / Fathnel | affichage fait, voisins hexagonaux non faits |
| Portes et cles | P2 | Fathnel | non fait |
| Extensions `.so` / `.dll` | P2 | Fathnel | non fait |
| Statistiques avec SDL_ttf | P3 | Ghilas | remplace par un texte dessine a la main |

### Difficultes communes

- Outils sous Windows : SDL 1.2 et SDL_gfx sont installes dans MSYS2 MINGW64,
  mais Git ne l'est pas. On compile donc dans le terminal MINGW64 et on utilise
  Git depuis PowerShell. `make` echoue dans PowerShell (`sdl-config` absent).
- Deux systemes : le projet doit compiler sous MSYS2 et sous Ubuntu. Le
  Makefile choisit les options selon le systeme (extension `.exe`,
  options donnees par `sdl-config`).
- Assemblage tardif : les deux parties du rendu final ont ete fusionnees le
  09/12. Comme les trois recherches ont la meme signature et remplissent le
  meme `SolverResult`, l'interface a pu les brancher sans modifier le moteur.

### Partie individuelle : Fathnel

**Organisation du code.** Le moteur est decoupe en modules qui ne dependent
pas de SDL : `maze` (la grille), `solver` (BFS), `structures` (pile, file, tas),
`solver_dfs`, `solver_astar` et `maze_io` (fichiers). On peut donc les tester
sans fenetre (`test_solver`, `test_p2`) et les compiler sur n'importe quelle
machine. Notions du cours utilisees : structures et enumerations (`Maze`,
`MazeCellType`, `SolverResult`), modules et en-tetes, allocation dynamique
(`malloc`, `calloc`, `realloc`), fichiers (`fopen`, `fprintf`, `fgetc`),
genericite avec `void *`, `memcpy` et pointeurs de fonctions (fonction de
comparaison du tas, tableau `ALGORITHMES` de `compare.c`).

**Fonctionnalites et optimisations.** Les structures generiques s'agrandissent
en doublant leur capacite, pour ne pas appeler `realloc` a chaque ajout. Le tas
trouve le plus petit element en temps constant et l'ajoute ou le retire en un
nombre d'etapes proportionnel au logarithme du nombre d'elements. A* utilise la
distance de Manhattan, qui ne surestime jamais la vraie distance : il trouve le
plus court chemin comme BFS, en explorant un tiers de cases en moins sur
`grand.txt`. La reconstruction du chemin est ecrite une seule fois et partagee
par DFS et A*. La comparaison montre aussi la limite d'A* : chaque case lui
coute plus cher, il est donc plus lent que BFS sur ces grilles.

**Difficultes.** Les pointeurs generiques (`void *`, calcul d'adresse octet
par octet avec `unsigned char *`, pointeurs de pointeurs pour liberer) et le
tas (un arbre range dans un tableau, ou il faut faire remonter ou descendre un
element). Je les ai depassees en avancant petit a petit, une fonction a la
fois, avec un test pour chaque structure (`test_pile`, `test_file`,
`test_tas`) avant de m'en servir dans DFS et A*.

**Lien avec la formation.** Le projet reprend le cours de langage C (structures,
modules, fichiers, genericite et pointeurs de fonctions), le cours
d'algorithmique (parcours en largeur et en profondeur, files et piles, complexite)
et le cours de Git (branches, Pull Requests, historique par auteur).
J'ai beaucoup aime ce projet, en particulier le travail en equipe avec Git,
l'ecriture d'un code generique reutilisable et la comparaison des algorithmes,
qui montre concretement ce que la theorie annonce.
