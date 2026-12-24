COMPILER = gcc
FLAGS = -Wall -Wextra
LIBRARIES = -lncurses

main: main.o
	$(CC) $(FLAGS) -o $@ $^ $(LIBRARIES)
