COMPILER = gcc
FLAGS = -Wall -Wextra -g
LIBRARIES = -lncurses

main: main.o
	$(COMPILER) $(FLAGS) -o $@ $^ $(LIBRARIES)

main.o: main.c
	$(COMPILER) $(FLAGS) -c main.c

clean:
	rm -f main.o main
