#include "maze_io.h"

#include <stdio.h>
#include <stdlib.h>


/* Convertit un type de case en caractère du fichier. */
char type_vers_caractere(MazeCellType type)
{
    switch (type) {
        case CELL_WALL:
            return '#';
        case CELL_EMPTY:
            return '.';
        case CELL_START:
            return 'S';
        case CELL_EXIT:
            return 'E';
        default:
            return '?'; 
    }
}

/* Convertit un caractère du fichier en type de case.
   Renvoie false si le caractère est inconnu. */
bool caractere_vers_type(int c, MazeCellType *type)
{
    switch (c) {
        case '#':
            *type = CELL_WALL;
            return true;
        case '.':
            *type = CELL_EMPTY;
            return true;
        case 'S':
            *type = CELL_START;
            return true;
        case 'E':
            *type = CELL_EXIT;
            return true;
        default:
            return false;
    }
}

bool maze_save(const Maze *maze, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) {
        return false;
    }

    fprintf(f, "%zu %zu\n", maze->width, maze->height);

    for (size_t y = 0; y < maze->height; y++) {
        for (size_t x = 0; x < maze->width; x++) {
            MazeCellType type;
            maze_get_cell(maze, x, y, &type);
            fputc(type_vers_caractere(type), f);
        }
        fputc('\n', f);
    }

    fclose(f);
    return true;
}

bool maze_load(Maze *maze, const char *path)
{
    FILE *f;
    size_t width, height;
    int c;
    MazeCellType type;

    f = fopen(path, "r");
    if (!f) {
        return false;
    }

    if (fscanf(f, "%zu %zu", &width, &height) != 2 || width <= 0 || height <= 0) {
        fclose(f);
        return false;
    }

    if (!maze_init(maze, width, height)) {
        fclose(f);
        return false;
    }

    for (size_t y = 0; y < height; y++) {
        for (size_t x = 0; x < width; x++) {
            do {
                c = fgetc(f);
            } while (c == '\n' || c == '\r');

            if (c == EOF || !caractere_vers_type(c, &type)) {
                maze_destroy(maze);
                fclose(f);
                return false;
            }

            maze_set_cell(maze, x, y, type);
        }
    }

    fclose(f);
    return true;
}