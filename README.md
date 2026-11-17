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

## Perimetre

Prototype uniquement. Les fonctions du rendu final (DFS, A*, generation,
hexagones, portes/cles et extensions) ne sont pas incluses.

References d'installation et API :
- https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-SDL
- https://packages.ubuntu.com/libsdl1.2-dev
- https://www.libsdl.org/release/SDL-1.2.15/docs/html/sdlpollevent.html
