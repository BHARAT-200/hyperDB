flags = -Wall -O2 -std=c17
ldflags = 

all: clean tree

tree: tree.o
	cc ${flags} $^ -o $@ ${ldflags}

tree.o: tree.c
	cc ${flags} -c $^

clean:
	rm -f *.o tree