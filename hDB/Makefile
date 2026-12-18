flags = -Wall -O2 -std=c17
ldflags = 

all: clean hyperDB

hyperDB: hyperDB.o
	cc ${flags} $^ -o $@

hyperDB.o: hyperDB.c
	cc ${flags} -c $^


clean:
	rm -f *.o hyperDB