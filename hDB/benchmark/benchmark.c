// benchmark.c
// Comprehensive benchmarking for hyperDB linear search implementation

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "../src/tree.h"

// Timing utilities
typedef struct {
    struct timespec start;
    struct timespec end;
} Timer;

void timer_start(Timer *t) {
    clock_gettime(CLOCK_MONOTONIC, &t->start);
}

double timer_end(Timer *t) {
    clock_gettime(CLOCK_MONOTONIC, &t->end);
    double elapsed = (t->end.tv_sec - t->start.tv_sec) * 1.0e9;
    elapsed += (t->end.tv_nsec - t->start.tv_nsec);
    return elapsed; // nanoseconds
}

// Statistics
typedef struct {
    double *samples;
    int count;
    int capacity;
} Stats;

Stats* stats_create(int capacity) {
    Stats *s = malloc(sizeof(Stats));
    s->samples = malloc(capacity * sizeof(double));
    s->count = 0;
    s->capacity = capacity;
    return s;
}

void stats_add(Stats *s, double value) {
    if (s->count < s->capacity) {
        s->samples[s->count++] = value;
    }
}

int compare_double(const void *a, const void *b) {
    double diff = *(double*)a - *(double*)b;
    if (diff < 0) return -1;
    if (diff > 0) return 1;
    return 0;
}

double stats_mean(Stats *s) {
    if (s->count == 0) return 0.0;
    double sum = 0.0;
    for (int i = 0; i < s->count; i++) {
        sum += s->samples[i];
    }
    return sum / s->count;
}

double stats_median(Stats *s) {
    if (s->count == 0) return 0.0;
    qsort(s->samples, s->count, sizeof(double), compare_double);
    if (s->count % 2 == 0) {
        return (s->samples[s->count/2 - 1] + s->samples[s->count/2]) / 2.0;
    } else {
        return s->samples[s->count/2];
    }
}

void stats_free(Stats *s) {
    free(s->samples);
    free(s);
}

// Dataset utilities
typedef struct {
    char **keys;
    char **values;
    int count;
} Dataset;

Dataset* dataset_create(int size) {
    Dataset *d = malloc(sizeof(Dataset));
    d->keys = malloc(size * sizeof(char*));
    d->values = malloc(size * sizeof(char*));
    d->count = size;
    return d;
}

void dataset_free(Dataset *d) {
    for (int i = 0; i < d->count; i++) {
        free(d->keys[i]);
        free(d->values[i]);
    }
    free(d->keys);
    free(d->values);
    free(d);
}

// Generate deterministic dataset
Dataset* generate_dataset(int size, unsigned int seed) {
    Dataset *d = dataset_create(size);
    srand(seed);
    
    for (int i = 0; i < size; i++) {
        char key[64];
        char value[128];
        snprintf(key, sizeof(key), "key_%08d_%04x", i, rand() & 0xFFFF);
        snprintf(value, sizeof(value), "value_%08d_%08x_%08x", 
                 i, rand(), rand());
        d->keys[i] = strdup(key);
        d->values[i] = strdup(value);
    }
    
    return d;
}

// Setup tree with dataset
void setup_tree_single_node(Dataset *d, const char *node_path) {
    // Clear any existing tree data (except root)
    // Note: In production this would need proper cleanup
    // For benchmark we start fresh each time
    
    Node *node = findNodeLinear((int8*)node_path);
    if (!node) {
        node = createNode((Node*)&root, (int8*)node_path);
        assert(node);
    }
    
    for (int i = 0; i < d->count; i++) {
        createLeaf(node, (int8*)d->keys[i], (int8*)d->values[i], 
                   (int16)strlen(d->values[i]));
    }
}

// Benchmarks

void benchmark_leaf_lookup_first(Node *node, Dataset *d, Stats *stats, int iterations) {
    Timer t;
    for (int iter = 0; iter < iterations; iter++) {
        timer_start(&t);
        Leaf *l = findLeafLinear((int8*)"/bench", (int8*)d->keys[0]);
        double elapsed = timer_end(&t);
        
        // Prevent optimization
        if (!l) fprintf(stderr, "ERROR: leaf not found\n");
        
        stats_add(stats, elapsed);
    }
}

void benchmark_leaf_lookup_middle(Node *node, Dataset *d, Stats *stats, int iterations) {
    Timer t;
    int mid = d->count / 2;
    
    for (int iter = 0; iter < iterations; iter++) {
        timer_start(&t);
        Leaf *l = findLeafLinear((int8*)"/bench", (int8*)d->keys[mid]);
        double elapsed = timer_end(&t);
        
        if (!l) fprintf(stderr, "ERROR: leaf not found\n");
        
        stats_add(stats, elapsed);
    }
}

void benchmark_leaf_lookup_last(Node *node, Dataset *d, Stats *stats, int iterations) {
    Timer t;
    int last = d->count - 1;
    
    for (int iter = 0; iter < iterations; iter++) {
        timer_start(&t);
        Leaf *l = findLeafLinear((int8*)"/bench", (int8*)d->keys[last]);
        double elapsed = timer_end(&t);
        
        if (!l) fprintf(stderr, "ERROR: leaf not found\n");
        
        stats_add(stats, elapsed);
    }
}

void benchmark_leaf_lookup_missing(Node *node, Stats *stats, int iterations) {
    Timer t;
    
    for (int iter = 0; iter < iterations; iter++) {
        timer_start(&t);
        Leaf *l = findLeafLinear((int8*)"/bench", (int8*)"missing_key_not_found");
        double elapsed = timer_end(&t);
        
        // Should not find it
        if (l) fprintf(stderr, "ERROR: found non-existent leaf\n");
        
        stats_add(stats, elapsed);
    }
}

void benchmark_leaf_lookup_random(Node *node, Dataset *d, Stats *stats, 
                                   int iterations, unsigned int seed) {
    Timer t;
    srand(seed);
    
    for (int iter = 0; iter < iterations; iter++) {
        int idx = rand() % d->count;
        timer_start(&t);
        Leaf *l = findLeafLinear((int8*)"/bench", (int8*)d->keys[idx]);
        double elapsed = timer_end(&t);
        
        if (!l) fprintf(stderr, "ERROR: leaf not found\n");
        
        stats_add(stats, elapsed);
    }
}

void benchmark_insert(Dataset *d, Stats *stats, int iterations) {
    // Benchmark insertion into an existing node
    for (int iter = 0; iter < iterations && iter < d->count; iter++) {
        Node *node = createNode((Node*)&root, (int8*)"/insert_bench");
        assert(node);
        
        Timer t;
        timer_start(&t);
        createLeaf(node, (int8*)d->keys[iter], (int8*)d->values[iter],
                   (int16)strlen(d->values[iter]));
        double elapsed = timer_end(&t);
        
        stats_add(stats, elapsed);
        
        // Clean up for next iteration (simplified)
        // In real benchmark this would need proper cleanup
    }
}

void benchmark_update_first(Node *node, Dataset *d, Stats *stats, int iterations) {
    Timer t;
    
    for (int iter = 0; iter < iterations; iter++) {
        Leaf *l = findLeafLinear((int8*)"/bench", (int8*)d->keys[0]);
        if (!l) {
            fprintf(stderr, "ERROR: leaf not found for update\n");
            continue;
        }
        
        timer_start(&t);
        // Simulate update: free old value, allocate new
        free(l->value);
        l->value = (int8*)strdup("updated_value");
        l->size = strlen("updated_value");
        double elapsed = timer_end(&t);
        
        stats_add(stats, elapsed);
    }
}

void benchmark_update_middle(Node *node, Dataset *d, Stats *stats, int iterations) {
    Timer t;
    int mid = d->count / 2;
    
    for (int iter = 0; iter < iterations; iter++) {
        Leaf *l = findLeafLinear((int8*)"/bench", (int8*)d->keys[mid]);
        if (!l) {
            fprintf(stderr, "ERROR: leaf not found for update\n");
            continue;
        }
        
        timer_start(&t);
        free(l->value);
        l->value = (int8*)strdup("updated_value");
        l->size = strlen("updated_value");
        double elapsed = timer_end(&t);
        
        stats_add(stats, elapsed);
    }
}

void benchmark_update_last(Node *node, Dataset *d, Stats *stats, int iterations) {
    Timer t;
    int last = d->count - 1;
    
    for (int iter = 0; iter < iterations; iter++) {
        Leaf *l = findLeafLinear((int8*)"/bench", (int8*)d->keys[last]);
        if (!l) {
            fprintf(stderr, "ERROR: leaf not found for update\n");
            continue;
        }
        
        timer_start(&t);
        free(l->value);
        l->value = (int8*)strdup("updated_value");
        l->size = strlen("updated_value");
        double elapsed = timer_end(&t);
        
        stats_add(stats, elapsed);
    }
}

void benchmark_node_lookup_chain(int chain_length, Stats *stats, int iterations) {
    // Create a chain of nodes
    Node *prev = (Node*)&root;
    char path[256];
    
    for (int i = 0; i < chain_length; i++) {
        snprintf(path, sizeof(path), "/node_%04d", i);
        Node *n = createNode(prev, (int8*)path);
        assert(n);
        prev = n;
    }
    
    // Benchmark lookup of nodes at different positions
    Timer t;
    for (int iter = 0; iter < iterations; iter++) {
        // Look up a node in the middle
        snprintf(path, sizeof(path), "/node_%04d", chain_length / 2);
        timer_start(&t);
        Node *n = findNodeLinear((int8*)path);
        double elapsed = timer_end(&t);
        
        if (!n) fprintf(stderr, "ERROR: node not found\n");
        
        stats_add(stats, elapsed);
    }
}

void print_benchmark_results(const char *name, Stats *stats, int dataset_size) {
    double mean = stats_mean(stats);
    double median = stats_median(stats);
    
    printf("%s,%d,%d,%.2f,%.2f\n",
           name, dataset_size, stats->count, mean, median);
}

void run_lookup_benchmarks(int size, int iterations) {
    printf("# Lookup benchmarks for size=%d, iterations=%d\n", size, iterations);
    
    Dataset *d = generate_dataset(size, 12345);
    setup_tree_single_node(d, "/bench");
    
    Node *node = findNodeLinear((int8*)"/bench");
    assert(node);
    
    // First element
    Stats *s = stats_create(iterations);
    benchmark_leaf_lookup_first(node, d, s, iterations);
    print_benchmark_results("lookup_first", s, size);
    stats_free(s);
    
    // Middle element
    s = stats_create(iterations);
    benchmark_leaf_lookup_middle(node, d, s, iterations);
    print_benchmark_results("lookup_middle", s, size);
    stats_free(s);
    
    // Last element
    s = stats_create(iterations);
    benchmark_leaf_lookup_last(node, d, s, iterations);
    print_benchmark_results("lookup_last", s, size);
    stats_free(s);
    
    // Missing element
    s = stats_create(iterations);
    benchmark_leaf_lookup_missing(node, s, iterations);
    print_benchmark_results("lookup_missing", s, size);
    stats_free(s);
    
    // Random lookups
    s = stats_create(iterations);
    benchmark_leaf_lookup_random(node, d, s, iterations, 54321);
    print_benchmark_results("lookup_random", s, size);
    stats_free(s);
    
    dataset_free(d);
}

void run_update_benchmarks(int size, int iterations) {
    printf("# Update benchmarks for size=%d, iterations=%d\n", size, iterations);
    
    Dataset *d = generate_dataset(size, 12345);
    setup_tree_single_node(d, "/bench");
    
    Node *node = findNodeLinear((int8*)"/bench");
    assert(node);
    
    // Update first
    Stats *s = stats_create(iterations);
    benchmark_update_first(node, d, s, iterations);
    print_benchmark_results("update_first", s, size);
    stats_free(s);
    
    // Update middle
    s = stats_create(iterations);
    benchmark_update_middle(node, d, s, iterations);
    print_benchmark_results("update_middle", s, size);
    stats_free(s);
    
    // Update last
    s = stats_create(iterations);
    benchmark_update_last(node, d, s, iterations);
    print_benchmark_results("update_last", s, size);
    stats_free(s);
    
    dataset_free(d);
}

int main(int argc, char *argv[]) {
    printf("# hyperDB Linear Search Benchmarks\n");
    printf("# Format: operation,dataset_size,iterations,mean_ns,median_ns\n");
    printf("operation,dataset_size,iterations,mean_ns,median_ns\n");
    
    int sizes[] = {100, 1000, 5000, 10000};
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
    
    int iterations = 1000; // iterations per test
    
    for (int i = 0; i < num_sizes; i++) {
        int size = sizes[i];
        
        // Reduce iterations for large datasets
        if (size >= 5000) {
            iterations = 100;
        }
        if (size >= 10000) {
            iterations = 50;
        }
        
        fprintf(stderr, "Running benchmarks for size=%d, iterations=%d...\n", 
                size, iterations);
        
        run_lookup_benchmarks(size, iterations);
        run_update_benchmarks(size, iterations);
        
        // Node chain benchmark (only for smaller sizes)
        if (size <= 1000) {
            Stats *s = stats_create(iterations);
            benchmark_node_lookup_chain(size, s, iterations);
            print_benchmark_results("node_lookup", s, size);
            stats_free(s);
        }
        
        fprintf(stderr, "Completed size=%d\n", size);
    }
    
    fprintf(stderr, "\nAll benchmarks completed successfully.\n");
    
    return 0;
}
