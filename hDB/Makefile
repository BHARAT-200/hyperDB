# hyperDB Makefile

CC = cc
CFLAGS = -Wall -O2 -std=c17
LDFLAGS =

# Source files
SRC_DIR = src
SRCS = $(SRC_DIR)/hyperDB.c $(SRC_DIR)/tree.c
OBJS = hyperDB.o tree.o
TARGET = hyperDB

# Benchmark
BENCH_DIR = benchmark
BENCH_SRC = $(BENCH_DIR)/benchmark.c
BENCH_OBJ = benchmark.o
BENCH_TARGET = bench
BENCH_TREE_OBJ = bench_tree.o

.PHONY: all clean benchmark asan

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

hyperDB.o: $(SRC_DIR)/hyperDB.c $(SRC_DIR)/hyperDB.h $(SRC_DIR)/tree.h
	$(CC) $(CFLAGS) -c $< -o $@

tree.o: $(SRC_DIR)/tree.c $(SRC_DIR)/tree.h
	$(CC) $(CFLAGS) -c $< -o $@

benchmark: $(BENCH_TARGET)

$(BENCH_TARGET): $(BENCH_OBJ) $(BENCH_TREE_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BENCH_OBJ): $(BENCH_SRC) $(SRC_DIR)/tree.h
	$(CC) $(CFLAGS) -c $< -o $@

$(BENCH_TREE_OBJ): $(SRC_DIR)/tree.c $(SRC_DIR)/tree.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o $(TARGET) $(BENCH_TARGET)

# AddressSanitizer build
asan: CFLAGS = -Wall -g -O0 -std=c17 -fsanitize=address -fno-omit-frame-pointer
asan: LDFLAGS = -fsanitize=address
asan: clean $(TARGET)
