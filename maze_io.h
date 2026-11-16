#ifndef MAZE_IO_H
#define MAZE_IO_H

#include "maze.h"

/* Sauvegarde le labyrinthe dans un fichier texte.
   Renvoie false si le fichier ne peut pas être écrit. */
bool maze_save(const Maze *maze, const char *path);

/* Charge un labyrinthe depuis un fichier texte (maze_init est fait ici).
   Renvoie false si le fichier est absent ou invalide ;
   dans ce cas, rien ne reste alloué. */
bool maze_load(Maze *maze, const char *path);
/* Convertit un type de case en caractère du fichier ('#', '.', 'S', 'E'). */
char type_vers_caractere(MazeCellType type);

#endif