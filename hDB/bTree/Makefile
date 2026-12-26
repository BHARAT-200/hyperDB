flags = -Wall -O0 -std=c17
ldflags =

all: htable

htable: htable.o
	cc $(flags) $^ -o $@ $(ldflags)

htable.o: htable.c htable.h
	cc $(flags) -c $< -o $@

clean:
	rm -f *.o htable

.PHONY: all clean