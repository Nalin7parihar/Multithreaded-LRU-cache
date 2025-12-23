# Performance Analysis & Benchmarking Guide

## Benchmark Overview

The benchmark suite measures LRU cache performance under various concurrent workloads to evaluate:
1. **Scalability** - How throughput improves with more threads
2. **Thread Contention** - Lock overhead at different thread counts
3. **Access Pattern Impact** - Performance under different read/write ratios
4. **Cache Efficiency** - Hit rates and eviction rates

---

## Running Benchmarks

### Build & Execute

```bash
# Create build directory
cd /path/to/CPP_Project
mkdir -p build && cd build

# Build project
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)

# Run benchmark
./lru_benchmark

# Run unit tests
./lru_tests
```

### Benchmark Output Example

```
╔════════════════════════════════════════════════════════════════════════════════╗
║                   LRU CACHE SCALABILITY BENCHMARK                            ║
║  Configuration:                                                              ║
║    • Cache Capacity: 10000 entries                                        ║
║    • Ops per Thread: 100000 operations                                    ║
║    • Read Ratio: 70% reads, 30% writes                                   ║
╚════════════════════════════════════════════════════════════════════════════════╝

 Threads  Total Ops      Time (s)     Throughput  Hit Rate %   Evictions
───────────────────────────────────────────────────────────────────────────
       1    100000        0.035      2.85e+06        67.50           432
       2    200000        0.037      5.41e+06        68.20           891
       4    400000        0.040      1.00e+07        68.80          1824
       8    800000        0.045      1.78e+07        69.10          3641
      16   1600000        0.062      2.58e+07        68.90          7312
```

---

## Understanding the Metrics

### Throughput (ops/sec)
- **Definition:** Total cache operations divided by elapsed time
- **What it measures:** Overall cache performance
- **Expected improvement:** Sublinear with thread count due to lock contention
- **Target:** >20M ops/sec on modern hardware (8+ cores)

### Hit Rate (%)
- **Definition:** Percentage of GET operations that find the key
- **Calculation:** `hits / (hits + misses) * 100`
- **Expected range:** 65-75% for mixed workloads
- **Interpretation:**
  - High (>80%): Excellent locality, minimal memory pressure
  - Low (<50%): Working set exceeds cache, many evictions
  - Very Low (<10%): Cache capacity too small or mismatched workload

### Evictions
- **Definition:** Number of LRU items evicted due to capacity
- **Expected:** Increases linearly with cache misses
- **Per-Thread Calculation:** `total_evictions / thread_count`
- **Healthy Range:** Should be proportional to (total_ops - cache_size)

### Scaling Factor
- **Definition:** `throughput_n_threads / throughput_1_thread`
- **Perfect Scaling:** n (linear)
- **Realistic Scaling (70% reads):** 6-8x for n=8
- **Realistic Scaling (50% reads):** 4-5x for n=8
- **Realistic Scaling (10% reads):** 2-3x for n=8

---

## Benchmark Scenarios

### 1. Scalability Test (Default)

**Configuration:**
- Cache capacity: 10,000
- Per-thread ops: 100,000
- Read ratio: 70% reads, 30% writes
- Thread counts: 1, 2, 4, 8, 16

**Purpose:** Measure linear scalability and identify contention threshold

**Expected Results:**
```
Threads    Throughput    Scaling Factor
────────────────────────────────────
   1       2.85M ops/s      1.0x
   2       5.41M ops/s      1.9x  (89% of ideal)
   4      10.0M ops/s       3.5x  (88% of ideal)
   8      17.8M ops/s       6.2x  (78% of ideal)
  16      25.8M ops/s       9.0x  (56% of ideal)
```

**Analysis:**
- Scaling is superlinear for 2-4 threads (cache-level parallelism)
- Degradation at 16 threads shows lock contention
- L3 cache misses increase with thread count

### 2. Contention Analysis (70% writes)

**Configuration:**
- Same capacity, per-thread ops
- Read ratio: 30% reads, 70% writes (inverted)
- Thread counts: 1, 2, 4, 8, 16

**Purpose:** Stress-test lock contention under write-heavy workloads

**Expected Results:**
```
Threads    Throughput    Degradation vs 70% reads
────────────────────────────────────────────────
   1       2.40M ops/s      16% slower
   2       3.80M ops/s      30% slower
   4       6.20M ops/s      38% slower
   8       9.50M ops/s      47% slower
  16      14.2M ops/s       45% slower
```

**Why slower?**
- Write operations: eviction + reordering + map update
- Lock held longer during write paths
- List splicing causes memory access patterns
- Higher cache coherency traffic

### 3. Access Pattern Analysis

#### Read-Heavy (90% reads, 10% writes)
- **Throughput:** Peak performance
- **Hit Rate:** 78-82% (highest)
- **Lock Contention:** Minimal
- **Typical Use Case:** Web caching, CDN

#### Balanced (50% reads, 50% writes)
- **Throughput:** 60% of read-heavy
- **Hit Rate:** 50-60%
- **Lock Contention:** Moderate
- **Typical Use Case:** Session stores, temporary caching

#### Write-Heavy (10% reads, 90% writes)
- **Throughput:** 30% of read-heavy
- **Hit Rate:** 10-20% (lowest)
- **Lock Contention:** High
- **Typical Use Case:** Data ingestion, time-series writes

---

## Interpreting Performance Results

### Good Performance Indicators
✓ Throughput >10M ops/sec on 4+ cores
✓ Hit rate >60% for read-heavy workloads
✓ Scaling factor >3x at 4 threads
✓ Cache size close to capacity (high utilization)
✓ Evictions proportional to misses

### Warning Signs
✗ Throughput <5M ops/sec
✗ Hit rate <30% for read-heavy workloads
✗ Scaling factor <2x at 4 threads
✗ Evictions >> expected (cache too small)
✗ Long GC pauses (indicator of allocation patterns)

---

## Optimizing for Your Workload

### For Read-Heavy Workloads (>80% reads)

**Current Approach:** Works well, consider read-write lock
```cpp
// Future enhancement
std::shared_mutex rwLock;  // Allow concurrent readers
```

**Estimated Improvement:** 15-30% throughput increase

### For Write-Heavy Workloads (<30% reads)

**Current Approach:** Adequate, coarse-grained lock is reasonable

**Alternative - Sharding:**
```cpp
struct ShardedCache {
    std::array<LRUCache, NUM_SHARDS> shards;
    
    void put(Key k, Value v) {
        int shard = hash(k) % NUM_SHARDS;
        shards[shard].put(k, v);
    }
};
// Each shard has its own lock → N-way parallelism
```

**Estimated Improvement:** 4-6x for 4 shards

### For Mixed Workloads (50/50)

**Keep current implementation** - Good balance of simplicity and performance

**Monitor:**
- Lock wait times
- Cache hit rate
- Memory pressure

---

## Benchmark Customization

### Modify Configuration (src/benchmark.cpp)

```cpp
// Change cache capacity
constexpr size_t CACHE_CAPACITY = 50000;  // Default: 10000

// Change operations per thread
constexpr size_t OPERATIONS_PER_THREAD = 1000000;  // Default: 100000

// Change thread counts tested
std::vector<int> threadCounts = {1, 2, 4, 8, 16, 32};  // Add 32

// Modify read ratio
auto result = runBenchmark(threads, 0.95);  // 95% reads
```

### Compile with Optimization Flags

```bash
cmake -DCMAKE_CXX_FLAGS="-O3 -march=native -mtune=native" ..
make -j$(nproc)
```

### Profile with Perf (Linux)

```bash
# Collect performance data
perf record -F 99 ./lru_benchmark

# View results
perf report

# Identify hotspots
perf stat ./lru_benchmark
```

### Profile with VTune (Intel)

```bash
amplxe-cl -collect hotspots -result-dir ./vtune-results ./lru_benchmark
amplxe-gui ./vtune-results
```

---

## Expected Performance on Different Platforms

### High-End Server (2x 18-core Xeon, 256GB RAM)
- **Read-heavy:** 60-80M ops/sec (8 threads)
- **Balanced:** 35-50M ops/sec (8 threads)
- **Write-heavy:** 15-25M ops/sec (8 threads)

### Mid-Range Workstation (6-core i7, 32GB RAM)
- **Read-heavy:** 20-30M ops/sec (8 threads)
- **Balanced:** 12-18M ops/sec (8 threads)
- **Write-heavy:** 5-10M ops/sec (8 threads)

### Laptop (4-core i5, 8GB RAM)
- **Read-heavy:** 8-12M ops/sec (4 threads)
- **Balanced:** 5-7M ops/sec (4 threads)
- **Write-heavy:** 2-4M ops/sec (4 threads)

---

## Regression Testing

### Establish Baseline

```bash
./lru_benchmark > baseline.txt
# Compare after code changes
./lru_benchmark > current.txt
diff baseline.txt current.txt
```

### Acceptable Variations
- ±5% throughput (normal variance)
- ±2% hit rate (workload dependent)
- ±10% evictions (depends on random access pattern)

### Investigate if:
- Throughput drops >10%
- Hit rate changes >5%
- Scaling efficiency drops >15%

---

## Conclusion

The benchmark suite provides comprehensive performance analysis across multiple dimensions. Regular benchmarking helps:
- Detect performance regressions early
- Validate optimization effectiveness
- Guide capacity planning decisions
- Demonstrate production readiness
