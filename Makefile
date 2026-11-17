CC = gcc
CFLAGS ?= -std=c11 -O2 -g
CFLAGS += -Wall -Wextra -Wpedantic
CPPFLAGS += -I.
SDL_CONFIG ?= sdl-config
SDL_CFLAGS = $(shell $(SDL_CONFIG) --cflags)
SDL_LIBS = $(shell $(SDL_CONFIG) --libs)

ifeq ($(OS),Windows_NT)
EXE = .exe
endif

# Le moteur et ses tests restent ceux de la branche moteur-bfs.
CORE = maze.c solver.c maze_io.c
UI = main.c render.c editor.c
HEADERS = maze.h solver.h maze_io.h render.h editor.h
APP = labyrinthe$(EXE)
TEST = test_solver$(EXE)

.PHONY: all run test check-sdl clean valgrind
all: $(APP)

check-sdl:
	@$(SDL_CONFIG) --version

$(APP): $(CORE) $(UI) $(HEADERS) | check-sdl
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) $(CORE) $(UI) -o $@ $(SDL_LIBS)

$(TEST): $(CORE) test_solver.c maze.h solver.h maze_io.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) test_solver.c -o $@

test: $(TEST)
	./$(TEST)

run: $(APP)
	./$(APP)

valgrind: $(TEST)
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./$(TEST)

clean:
	rm -f $(APP) $(TEST)
