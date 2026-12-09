CC = gcc
CFLAGS ?= -std=c11 -O2 -g
CFLAGS += -Wall -Wextra -Wpedantic
CPPFLAGS += -I.
SDL_CONFIG ?= sdl-config
SDL_CFLAGS = $(shell $(SDL_CONFIG) --cflags)
# SDL_gfx (vu en cours) sert a dessiner les hexagones.
SDL_LIBS = $(shell $(SDL_CONFIG) --libs) -lSDL_gfx

ifeq ($(OS),Windows_NT)
EXE = .exe
endif

# Moteur (Fathnel) : BFS, DFS, A* et structures generiques.
CORE = maze.c solver.c maze_io.c structures.c solver_dfs.c solver_astar.c
UI = main.c render.c editor.c generator.c
HEADERS = maze.h solver.h maze_io.h structures.h render.h editor.h generator.h
APP = labyrinthe$(EXE)
TEST = test_solver$(EXE)
TEST_GEN = test_generator$(EXE)
TEST_P2 = test_p2$(EXE)
COMPARE = compare$(EXE)

.PHONY: all run test check-sdl clean valgrind comparer
all: $(APP)

check-sdl:
	@$(SDL_CONFIG) --version

$(APP): $(CORE) $(UI) $(HEADERS) | check-sdl
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) $(CORE) $(UI) -o $@ $(SDL_LIBS)

$(TEST): $(CORE) test_solver.c maze.h solver.h maze_io.h structures.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) test_solver.c -o $@

$(TEST_GEN): $(CORE) generator.c test_generator.c maze.h solver.h generator.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) generator.c test_generator.c -o $@

$(TEST_P2): $(CORE) test_p2.c maze.h solver.h maze_io.h structures.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) test_p2.c -o $@

$(COMPARE): $(CORE) compare.c maze.h solver.h maze_io.h structures.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) compare.c -o $@

test: $(TEST) $(TEST_GEN) $(TEST_P2)
	./$(TEST)
	./$(TEST_GEN)
	./$(TEST_P2)

comparer: $(COMPARE)
	./$(COMPARE)

run: $(APP)
	./$(APP)

valgrind: $(TEST) $(TEST_GEN) $(TEST_P2)
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./$(TEST)
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./$(TEST_GEN)
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./$(TEST_P2)

clean:
	rm -f $(APP) $(TEST) $(TEST_GEN) $(TEST_P2) $(COMPARE)
