# hyperDB Performance Benchmarks

This document covers the performance characteristics of the linear search implementation. All measurements were taken on macOS with an optimized build (`-O2`).

## Methodology

**Direct tree benchmarks** measure the actual lookup/update functions without network overhead. We use `CLOCK_MONOTONIC` for nanosecond-precision timing. Each test runs multiple iterations (1000 for small datasets, 50-100 for large ones) and reports mean and median times.

**TCP benchmarks** measure end-to-end latency including network stack, parsing, execution, and response formatting. These use standard `nc` connections with real server instances.

Datasets are generated deterministically (fixed random seed) so results are reproducible.

## Direct Tree Operation Results

### Lookup Performance

| Dataset Size | First | Middle | Last | Missing | Random Avg |
|--------------|-------|--------|------|---------|------------|
| 100 | 19ns | 154ns | 275ns | 234ns | 147ns |
| 1,000 | 19ns | 3,202ns | 6,454ns | 6,391ns | 2,845ns |
| 5,000 | 20ns | 14,450ns | 28,840ns | 29,290ns | 14,410ns |
| 10,000 | 20ns | 85,240ns | 118,080ns | 118,040ns | 50,840ns |

**Key observations:**
- First element lookup is constant time regardless of dataset size (~20ns)
- Middle and last element times scale linearly with size
- Missing key requires full scan, so it matches last-element time

### Update Performance

Update times are essentially constant (20-80ns) across all dataset sizes. This makes sense - we're just doing a malloc/free/strcpy after finding the leaf. The lookup dominates.

| Dataset Size | First | Middle | Last |
|--------------|-------|--------|------|
| 100 | 37ns | 30ns | 26ns |
| 1,000 | 46ns | 66ns | 49ns |
| 5,000 | 50ns | 80ns | 60ns |
| 10,000 | 60ns | 40ns | 20ns |

### Node Lookup

Node chain traversal also scales linearly:

| Nodes | Time |
|-------|------|
| 100 | 301ns |
| 1,000 | 4,435ns |

## TCP Command Latency

Measured over 100 iterations each:

| Command | Mean | Median |
|---------|------|--------|
| INSERT | 5.209ms | 5.184ms |
| SELECT | 5.319ms | 5.281ms |
| UPDATE | 5.252ms | 5.232ms |
| DELETE | 5.248ms | 5.269ms |

Network overhead is roughly 5.2ms per command, regardless of which operation. This completely dominates the actual tree operations for small datasets.

## Complexity Analysis

**SELECT**: O(N + M)
- N = number of nodes to traverse to find the target path
- M = number of leaves to scan to find the key
- In practice, N is usually small (< 100) so M dominates

**INSERT**: O(M)
- Must traverse to the last leaf to append the new one
- Then O(1) for the actual insertion

**UPDATE**: O(N + M) + O(V)
- Same lookup as SELECT
- Plus realloc for the new value (V = value size)

**DELETE**: O(N + M) + O(1)
- Lookup to find the leaf
- Pointer manipulation to unlink it

For typical usage, M (leaves per node) is the main variable affecting performance.

## Bottlenecks

**Primary: Linear leaf scan**

With 10,000 leaves, we're doing ~118μs for a worst-case lookup. The search walks the entire chain one pointer at a time, comparing strings as it goes. This is the obvious target for optimization.

Adding a hash table would change this from O(M) to O(1). Based on the numbers, we'd go from 118μs to something closer to 1μs for large datasets. That's a 100x improvement, give or take.

**Secondary: TCP overhead**

5ms per command is a lot compared to the microsecond-level tree operations. For a 100-element lookup (150ns), the network overhead is 33,000x the actual work.

This is inherent to the single-threaded accept-execute-respond loop. Not really fixable without threading or async I/O, which would complicate things significantly.

**Tertiary: Node chain traversal**

Less important since node chains are typically shallow, but still linear. A global hash table for paths would help here too.

## What the Numbers Tell Us

For small datasets (< 1,000 items), the current implementation is actually pretty fast. Single-digit microseconds for most operations is fine for a lot of use cases.

The linear search becomes a problem when you're storing 10,000+ items per node. At that point you're looking at 100μs+ per lookup, and network clients see 5ms+ per command.

The TCP overhead matters more than the algorithm for typical session-storage workloads. If you're only storing hundreds of keys, the 5ms network round trip is your real bottleneck, not the 3μs tree traversal.

## Realistic Expectations for Hash Tables

Hash table insertion for leaf lookups would probably give:
- ~100x faster for 10,000 element datasets
- ~10x faster for 1,000 elements
- Minimal difference for 100 elements (already sub-microsecond)

The TCP overhead stays the same, so network clients still see ~5ms per command. The improvement would only matter for direct API usage or very large datasets.

There's also overhead to maintain the hash table (computing hashes, handling collisions, rehashing on growth). The implementation would be more complex, and there'd be a memory cost (~8 bytes per bucket).

## Conclusions

The linear search implementation works fine for small to medium datasets. It's simple, correct, and easy to understand.

For larger datasets or high-performance requirements, hash tables are the obvious next step. The benchmarks show clear O(M) scaling, and the numbers suggest hash tables would help significantly.

The TCP overhead is a bigger issue than the search algorithm for most real-world usage. If you need high throughput, you'd want to look at batching, pipelining, or switching to an async model - not just faster lookups.

---

**Test Environment**: macOS, clang with `-O2 -std=c17`  
**Timing**: `CLOCK_MONOTONIC` with nanosecond precision  
**Reproducibility**: Fixed random seed (12345), deterministic data generation
