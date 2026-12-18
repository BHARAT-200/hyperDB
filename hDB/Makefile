flags = -Wall -O2 -std=c17
ldflags = 

all: clean hyperDB tree

tree: tree.o
	cc ${flags} $^ -o $@ ${ldflags}

tree.o: tree.c
	cc ${flags} -c $^

hyperDB: hyperDB.o
	cc ${flags} $^ -o $@ ${ldflags}

hyperDB.o: hyperDB.c
	cc ${flags} -c $^


clean:
	rm -f *.o hyperDB tree