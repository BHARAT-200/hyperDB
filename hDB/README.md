# hyperDB

A simple in-memory key-value store with hierarchical organization and a TCP interface. Written in C17 for learning and experimentation.

## What is it?

hyperDB lets you organize key-value pairs in a tree-like hierarchy. Think of it like a filesystem where you create paths like `/users/alice`, and then store data at those locations.

It's intentionally simple - single-threaded, no persistence, linear search. This makes it easy to understand and modify, which was the whole point.

## Architecture

The database uses two main structures:

**Nodes** represent paths in the hierarchy (like `/users` or `/users/alice`). They're linked together in a chain using a `leftLink` pointer, forming the path structure.

**Leaves** store the actual key-value data. Each node can have multiple leaves attached via `rightLink` pointers, forming a simple linked list of data items.

Here's a quick example:
```
/users (node)
  ├─ count: "2" (leaf)
  └─ /users/alice (node)
       ├─ name: "Alice" (leaf)
       ├─ email: "alice@example.com" (leaf)
       └─ age: "25" (leaf)
```

The search is linear - we walk through the node chain to find the right path, then walk through the leaf chain to find the key. It's O(N+M) where N is nodes and M is leaves. Not fast, but simple and correct.

## Commands

### CREATE
Make a new node. Parent must exist first.
```
create /users
create /users/alice
```

### INSERT
Add a key-value pair to an existing node.
```
insert /users/alice name Alice
insert /users/alice email alice@example.com
```

### SELECT
Get a value by key.
```
select /users/alice name
→ Alice
```

### UPDATE
Change an existing value.
```
update /users/alice email alice@newdomain.com
```

### DELETE
Remove a key-value pair.
```
delete /users/alice email
```

## Building and Running

### Build
```bash
cd /Users/bharat/hyperDB/hDB
make
```

This creates the `hyperDB` binary. No external dependencies needed.

### Run the server
```bash
./hyperDB 6767
```

You'll see: `server listening on 127.0.0.1: 6767`

The port defaults to 6767 but you can pass any port as an argument.

### Connect with netcat
In a new terminal:
```bash
nc 127.0.0.1 6767
```

You'll get: `100, connected to hDB server`

Now you can type commands directly.

### Quick test
```
create /test
insert /test hello world
select /test hello
→ world
update /test hello universe
select /test hello
→ universe
delete /test hello
select /test hello
→ ERROR: key not found: hello
```

Press Ctrl+C in the server terminal to stop it.

## Benchmarking

### Direct tree benchmarks
Tests the lookup and update functions directly (no network overhead):
```bash
make benchmark
./bench > my_results.csv
```

Takes about 10-20 seconds. Output is CSV with timings in nanoseconds.

### TCP benchmarks
Tests end-to-end command latency over the network:
```bash
./benchmark/benchmark_tcp.sh > my_tcp_results.csv
```

This starts its own server instance, so make sure nothing else is running on port 6767.

Pre-run results are in `benchmark/benchmark_results.csv` and `benchmark/tcp_results.csv`.

See `BENCHMARK_REPORT.md` for detailed analysis.

## Performance

For 1,000 elements:
- First lookup: ~20ns
- Average lookup: ~3μs
- Worst case (last): ~9μs

For 10,000 elements:
- First lookup: ~20ns
- Average lookup: ~50-85μs
- Worst case: ~118μs

TCP adds ~5ms per command regardless of operation, which dominates for small datasets.

The linear search means lookup time grows with the number of leaves in a node. If you need to handle more than 10,000 items per node efficiently, you'll want to add hash tables (see future work in BENCHMARK_REPORT.md).

## Limitations

**By design:**
- Linear search only (O(M) per lookup)
- Single-threaded (one client at a time)
- No persistence (everything lost on restart)
- No authentication (localhost only)
- In-memory only

**Good for:**
- Session storage
- Configuration caches
- Small to medium datasets (100-10K items per node)
- Learning and experimentation

**Not suitable for:**
- Large-scale storage (>50K items per node)
- Production databases requiring durability
- High-throughput services
- Anything on the public internet

## Project Structure

```
src/           - Server and tree implementation (1,520 lines of C)
benchmark/     - Performance testing tools and results
Makefile       - Build configuration
README.md      - This file
BENCHMARK_REPORT.md - Detailed performance analysis
```

## Troubleshooting

**Port already in use:**
```bash
lsof -ti:6767 | xargs kill -9
# or use a different port
./hyperDB 7777
```

**Can't connect with nc:**
Make sure the server is actually running (check for the "listening" message).

**Build fails:**
You need a C17-compatible compiler. Run `cc --version` to check.

## Future Work

The obvious next step is adding hash tables for O(1) lookups instead of O(M). Based on the benchmarks, this should give roughly 100x speedup for 10,000 elements.

Other possibilities: multi-threading, persistence, better memory management. But those change the simplicity vs. performance tradeoff significantly.

## Implementation Notes

This was built over 10 development steps, from basic TCP server to full CRUD operations, error handling, and benchmarking. During development, all 185 regression tests passed and AddressSanitizer found zero memory issues.

The code is intentionally straightforward - no clever tricks or optimizations. If you want to understand how a database works at a basic level, this is a good place to start reading.

---

Built with C17 on macOS. Should work on any POSIX system with minimal changes.
