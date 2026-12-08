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
- `editor.c/h` : conversion des clics en cases et edition.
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

Les fichiers du moteur et `test_solver.c` restent ceux de la branche
`moteur-bfs`.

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

## MSYS2 UCRT64

```bash
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL
make
./labyrinthe.exe exemples/demo.txt
make test
```

## Ubuntu

```bash
sudo apt update
sudo apt install build-essential libsdl1.2-dev valgrind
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
| B | Lancer BFS : exploration bleue, chemin jaune |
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

Non realise cote moteur : voisins hexagonaux, portes et cles, extensions
chargees en bibliotheques dynamiques.

References d'installation et API :
- https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-SDL
- https://packages.ubuntu.com/libsdl1.2-dev
- https://www.libsdl.org/release/SDL-1.2.15/docs/html/sdlpollevent.html
