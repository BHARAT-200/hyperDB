#!/usr/bin/env bash
# TCP benchmark for hyperDB server
# Measures command latency through the network interface

PORT=6767
HOST="127.0.0.1"
ITERATIONS=100

echo "# hyperDB TCP Benchmark"
echo "# Measuring network + command latency"
echo "operation,iterations,mean_ms,median_ms"

# Start server
./hyperDB $PORT > /tmp/benchmark_server.log 2>&1 &
SERVER_PID=$!
sleep 2

if ! kill -0 $SERVER_PID 2>/dev/null; then
    echo "ERROR: Server failed to start"
    exit 1
fi

# Warmup
echo -e "create /warmup\ninsert /warmup key value" | nc $HOST $PORT > /dev/null 2>&1

# Function to measure command timing
measure_command() {
    local name="$1"
    local command="$2"
    local iterations="$3"
    
    local times=()
    
    for ((i=0; i<iterations; i++)); do
        start=$(date +%s%N)
        echo -e "$command" | nc $HOST $PORT > /dev/null 2>&1
        end=$(date +%s%N)
        elapsed=$((end - start))
        elapsed_ms=$(awk "BEGIN {printf \"%.3f\", $elapsed / 1000000}")
        times+=($elapsed_ms)
    done
    
    # Calculate mean
    sum=0
    for t in "${times[@]}"; do
        sum=$(awk "BEGIN {printf \"%.3f\", $sum + $t}")
    done
    mean=$(awk "BEGIN {printf \"%.3f\", $sum / ${#times[@]}}")
    
    # Calculate median (simple sort)
    sorted=($(printf '%s\n' "${times[@]}" | sort -n))
    mid=$((${#sorted[@]} / 2))
    if [ $((${#sorted[@]} % 2)) -eq 0 ]; then
        median=$(awk "BEGIN {printf \"%.3f\", (${sorted[$mid-1]} + ${sorted[$mid]}) / 2}")
    else
        median=${sorted[$mid]}
    fi
    
    echo "$name,$iterations,$mean,$median"
}

# Benchmark CREATE
echo "# Benchmarking CREATE..." >&2
for i in $(seq 1 $ITERATIONS); do
    echo -e "create /bench_$i" | nc $HOST $PORT > /dev/null 2>&1
done

# Measure INSERT
echo "# Benchmarking INSERT..." >&2
measure_command "insert" "insert /bench_1 key_test value_test" $ITERATIONS

# Measure SELECT
echo "# Benchmarking SELECT..." >&2
measure_command "select" "select /bench_1 key_test" $ITERATIONS

# Measure UPDATE
echo "# Benchmarking UPDATE..." >&2
measure_command "update" "update /bench_1 key_test new_value" $ITERATIONS

# Setup for DELETE benchmark (need multiple keys)
for i in $(seq 1 $ITERATIONS); do
    echo -e "insert /bench_1 del_key_$i value" | nc $HOST $PORT > /dev/null 2>&1
done

# Measure DELETE
echo "# Benchmarking DELETE..." >&2
measure_command "delete" "delete /bench_1 del_key_1" $ITERATIONS

# Cleanup
kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

echo "# TCP benchmark completed" >&2
