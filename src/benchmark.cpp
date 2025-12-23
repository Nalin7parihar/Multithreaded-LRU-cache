/**
 * @file benchmark.cpp
 * @brief Benchmarking driver for Thread-Safe LRU Cache
 * 
 * Measures:
 * - Throughput (operations per second)
 * - Cache hit/miss ratios
 * - Contention under varying thread counts
 * - Scalability with increasing concurrency
 */

#include "sharded_lru_cache.h"
#include <thread>
#include <vector>
#include <chrono>
#include <random>
#include <iostream>
#include <iomanip>
#include <atomic>

// Test configuration
constexpr size_t CACHE_CAPACITY = 10000;
constexpr size_t OPERATIONS_PER_THREAD = 100000;
constexpr int WARM_UP_OPERATIONS = 10000;
constexpr size_t SHARDS = 8;  // Number of shards to reduce contention

/**
 * Benchmark parameters and results
 */
struct BenchmarkResult {
    int threadCount;
    size_t totalOperations;
    double elapsedSeconds;
    double throughput;  // Operations per second
    size_t totalHits;
    size_t totalMisses;
    double hitRate;
    size_t totalEvictions;

    void print() const {
        std::cout << std::setw(8) << threadCount
                  << std::setw(12) << totalOperations
                  << std::setw(12) << std::fixed << std::setprecision(3) << elapsedSeconds
                  << std::setw(15) << std::scientific << std::setprecision(2) << throughput
                  << std::setw(12) << std::fixed << std::setprecision(2) << (hitRate * 100)
                  << std::setw(12) << totalEvictions
                  << "\n";
    }
};

/**
 * Worker thread function
 * Performs random reads and writes to stress-test the cache
 * 
 * @param cache Shared LRU cache instance
 * @param operationCount Number of operations to perform
 * @param readRatio Ratio of read operations (0.0 to 1.0)
 */
void workerThread(ShardedLRUCache<int, int, SHARDS>* cache, 
                  size_t operationCount, 
                  double readRatio = 0.7) {
    // Set up random number generation
    std::mt19937 gen(std::this_thread::get_id() == std::thread::id() 
                     ? 0 
                     : std::hash<std::thread::id>{}(std::this_thread::get_id()));
    std::uniform_int_distribution<> keyDist(0, CACHE_CAPACITY - 1);
    std::uniform_real_distribution<> opDist(0.0, 1.0);
    std::uniform_int_distribution<> valueDist(0, 99999);

    for (size_t i = 0; i < operationCount; ++i) {
        int key = keyDist(gen);
        
        // Decide operation: read or write
        if (opDist(gen) < readRatio) {
            // Read operation (typically more common)
            cache->get(key);
        } else {
            // Write operation
            int value = valueDist(gen);
            cache->put(key, value);
        }
    }
}

/**
 * Run a single benchmark with specified thread count
 * 
 * @param threadCount Number of concurrent threads
 * @param readRatio Ratio of read operations (default 70% reads)
 * @return BenchmarkResult containing metrics
 */
BenchmarkResult runBenchmark(int threadCount, double readRatio = 0.7) {
    ShardedLRUCache<int, int, SHARDS> cache(CACHE_CAPACITY);

    // Warm-up phase: populate cache with initial data
    std::cout << "  Warming up with " << threadCount << " thread(s)...\n";
    std::vector<std::thread> warmupThreads;
    for (int i = 0; i < threadCount; ++i) {
        warmupThreads.emplace_back(workerThread, &cache, WARM_UP_OPERATIONS, readRatio);
    }
    for (auto& t : warmupThreads) {
        t.join();
    }

    // Measurement phase
    std::cout << "  Running benchmark with " << threadCount << " thread(s)...\n";
    auto startTime = std::chrono::high_resolution_clock::now();

    // Create worker threads
    std::vector<std::thread> threads;
    for (int i = 0; i < threadCount; ++i) {
        threads.emplace_back(workerThread, &cache, OPERATIONS_PER_THREAD, readRatio);
    }

    // Wait for all threads to complete
    for (auto& t : threads) {
        t.join();
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
        endTime - startTime);
    double elapsedSeconds = duration.count() / 1e6;

    // Collect results
    auto stats = cache.getStats();
    size_t totalOperations = static_cast<size_t>(threadCount) * OPERATIONS_PER_THREAD;
    double throughput = totalOperations / elapsedSeconds;
    double hitRate = (stats.hits + stats.misses > 0) 
        ? (static_cast<double>(stats.hits) / (stats.hits + stats.misses)) 
        : 0.0;

    return {
        threadCount,
        totalOperations,
        elapsedSeconds,
        throughput,
        stats.hits,
        stats.misses,
        hitRate,
        stats.evictions
    };
}

/**
 * Run scalability analysis across thread counts
 * Tests with 1, 2, 4, 8, 16 threads to show contention effects
 */
void runScalabilityTest() {
    std::cout << "\n" 
              << "╔════════════════════════════════════════════════════════════════════════════════╗\n"
              << "║                   LRU CACHE SCALABILITY BENCHMARK                            ║\n"
              << "║                                                                              ║\n"
              << "║  Configuration:                                                              ║\n"
              << "║    • Cache Capacity: " << std::setw(8) << CACHE_CAPACITY << " entries                                        ║\n"
              << "║    • Ops per Thread: " << std::setw(8) << OPERATIONS_PER_THREAD << " operations                                ║\n"
              << "║    • Read Ratio: 70% reads, 30% writes                                     ║\n"
              << "║    • Warm-up: " << std::setw(8) << WARM_UP_OPERATIONS << " ops per thread                                  ║\n"
              << "╚════════════════════════════════════════════════════════════════════════════════╝\n\n";

    // Print header
    std::cout << std::setw(8) << "Threads"
              << std::setw(12) << "Total Ops"
              << std::setw(12) << "Time (s)"
              << std::setw(15) << "Throughput"
              << std::setw(12) << "Hit Rate %"
              << std::setw(12) << "Evictions"
              << "\n";
    std::cout << std::string(71, '-') << "\n";

    // Test with varying thread counts
    std::vector<int> threadCounts = {1, 2, 4, 8, 16};
    std::vector<BenchmarkResult> results;

    for (int threads : threadCounts) {
        auto result = runBenchmark(threads, 0.7);
        result.print();
        results.push_back(result);
    }

    // Analysis
    std::cout << "\n" << std::string(71, '-') << "\n";
    std::cout << "\nScalability Analysis:\n";
    
    double baseline = results[0].throughput;
    for (size_t i = 0; i < results.size(); ++i) {
        double scaling = results[i].throughput / baseline;
        std::cout << "  Threads: " << results[i].threadCount 
                  << " → Scaling: " << std::fixed << std::setprecision(2) << scaling << "x\n";
    }

    // Hit rate analysis
    std::cout << "\nCache Efficiency:\n";
    for (const auto& result : results) {
        std::cout << "  Threads: " << result.threadCount 
                  << " → Hit Rate: " << std::fixed << std::setprecision(1) 
                  << (result.hitRate * 100) << "%\n";
    }
}

/**
 * Run contention analysis with high write ratio
 */
void runContentionTest() {
    std::cout << "\n" 
              << "╔════════════════════════════════════════════════════════════════════════════════╗\n"
              << "║                   CONTENTION ANALYSIS (70% writes)                            ║\n"
              << "╚════════════════════════════════════════════════════════════════════════════════╝\n\n";

    std::cout << std::setw(8) << "Threads"
              << std::setw(12) << "Total Ops"
              << std::setw(12) << "Time (s)"
              << std::setw(15) << "Throughput"
              << std::setw(12) << "Hit Rate %"
              << std::setw(12) << "Evictions"
              << "\n";
    std::cout << std::string(71, '-') << "\n";

    std::vector<int> threadCounts = {1, 2, 4, 8, 16};
    for (int threads : threadCounts) {
        auto result = runBenchmark(threads, 0.3);  // 30% reads, 70% writes
        result.print();
    }
}

/**
 * Test concurrent access patterns
 */
void runAccessPatternTest() {
    std::cout << "\n" 
              << "╔════════════════════════════════════════════════════════════════════════════════╗\n"
              << "║                   ACCESS PATTERN ANALYSIS                                    ║\n"
              << "╚════════════════════════════════════════════════════════════════════════════════╝\n\n";

    // Read-heavy workload (typical for caches)
    std::cout << "Read-Heavy (90% reads, 10% writes):\n";
    std::cout << std::setw(8) << "Threads"
              << std::setw(12) << "Total Ops"
              << std::setw(12) << "Time (s)"
              << std::setw(15) << "Throughput"
              << std::setw(12) << "Hit Rate %"
              << "\n"
              << std::string(59, '-') << "\n";

    for (int threads : {1, 4, 8}) {
        auto result = runBenchmark(threads, 0.9);
        result.print();
    }

    // Balanced workload
    std::cout << "\nBalanced (50% reads, 50% writes):\n";
    std::cout << std::setw(8) << "Threads"
              << std::setw(12) << "Total Ops"
              << std::setw(12) << "Time (s)"
              << std::setw(15) << "Throughput"
              << std::setw(12) << "Hit Rate %"
              << "\n"
              << std::string(59, '-') << "\n";

    for (int threads : {1, 4, 8}) {
        auto result = runBenchmark(threads, 0.5);
        result.print();
    }

    // Write-heavy workload
    std::cout << "\nWrite-Heavy (10% reads, 90% writes):\n";
    std::cout << std::setw(8) << "Threads"
              << std::setw(12) << "Total Ops"
              << std::setw(12) << "Time (s)"
              << std::setw(15) << "Throughput"
              << std::setw(12) << "Hit Rate %"
              << "\n"
              << std::string(59, '-') << "\n";

    for (int threads : {1, 4, 8}) {
        auto result = runBenchmark(threads, 0.1);
        result.print();
    }
}

int main() {
    std::cout << "\n╔════════════════════════════════════════════════════════════════════════════════╗\n"
              << "║         Multithreaded LRU Cache - Comprehensive Benchmark Suite              ║\n"
              << "║                   C++17 • STL • Thread-Safe • Linux                          ║\n"
              << "╚════════════════════════════════════════════════════════════════════════════════╝\n";

    try {
        // Run all benchmark suites
        runScalabilityTest();
        runContentionTest();
        runAccessPatternTest();

        std::cout << "\n" 
                  << "╔════════════════════════════════════════════════════════════════════════════════╗\n"
                  << "║                      Benchmark Completed Successfully                        ║\n"
                  << "╚════════════════════════════════════════════════════════════════════════════════╝\n\n";

    } catch (const std::exception& e) {
        std::cerr << "Error during benchmark: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
