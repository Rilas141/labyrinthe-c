# Labyrinthe - prototype SDL 1.2

Prototype en C : editeur a la souris, recherche BFS animee, sauvegarde et
chargement d'un labyrinthe au format texte.

## Organisation

- `maze.c/h` : structure du labyrinthe et acces aux voisins.
- `solver.c/h` : moteur BFS, ordre de visite et reconstruction du chemin.
- `maze_io.c/h` : sauvegarde et chargement.
- `test_solver.c` : tests du moteur fournis sur la branche moteur-bfs.
- `render.c/h` : affichage SDL, boutons, grille et couleurs.
- `editor.c/h` : conversion des clics en cases et edition.
- `main.c` : boucle des evenements, animation et integration des modules.
- `Makefile` : compilation de l'application et des tests.

Les fichiers du moteur et `test_solver.c` restent ceux de la branche
`moteur-bfs`. Les ajouts d'interface et d'integration ont ete prepares avec
assistance IA et doivent etre relus et compris avant presentation.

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

Prototype uniquement. Les fonctions du rendu final (DFS, A*, generation,
hexagones, portes/cles et extensions) ne sont pas incluses.

References d'installation et API :
- https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-SDL
- https://packages.ubuntu.com/libsdl1.2-dev
- https://www.libsdl.org/release/SDL-1.2.15/docs/html/sdlpollevent.html
