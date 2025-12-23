/**
 * @file test_cache.cpp
 * @brief Unit tests for Thread-Safe LRU Cache
 * 
 * Tests cover:
 * - Basic operations (get, put, remove)
 * - LRU eviction policy
 * - Thread safety under concurrent access
 * - Edge cases and error conditions
 * - Statistics tracking
 */

#include "lru_cache.h"
#include <thread>
#include <vector>
#include <cassert>
#include <iostream>
#include <chrono>
#include <atomic>

// Simple assertion helper
#define TEST_ASSERT(condition, message) \
    if (!(condition)) { \
        std::cerr << "TEST FAILED: " << message << "\n"; \
        throw std::runtime_error(message); \
    }

/**
 * Test 1: Basic get/put operations
 */
void testBasicOperations() {
    std::cout << "Test 1: Basic Operations... ";
    LRUCache<int, int> cache(5);

    // Test initial state
    TEST_ASSERT(cache.size() == 0, "Initial cache should be empty");
    TEST_ASSERT(!cache.contains(1), "Cache should not contain key 1");

    // Test put and get
    cache.put(1, 100);
    TEST_ASSERT(cache.size() == 1, "Cache should have 1 item");
    TEST_ASSERT(cache.contains(1), "Cache should contain key 1");

    auto value = cache.get(1);
    TEST_ASSERT(value.has_value(), "Get should return value");
    TEST_ASSERT(value.value() == 100, "Value should be 100");

    // Test miss
    auto miss = cache.get(999);
    TEST_ASSERT(!miss.has_value(), "Get should return nullopt for missing key");

    std::cout << "✓ PASSED\n";
}

/**
 * Test 2: LRU eviction policy
 */
void testLRUEviction() {
    std::cout << "Test 2: LRU Eviction... ";
    LRUCache<int, int> cache(3);

    // Fill cache to capacity
    cache.put(1, 10);
    cache.put(2, 20);
    cache.put(3, 30);
    TEST_ASSERT(cache.size() == 3, "Cache should have 3 items");

    // Add 4th item - should evict LRU (key 1)
    cache.put(4, 40);
    TEST_ASSERT(cache.size() == 3, "Cache should still have 3 items");
    TEST_ASSERT(!cache.contains(1), "Key 1 should be evicted");
    TEST_ASSERT(cache.contains(2), "Key 2 should still exist");
    TEST_ASSERT(cache.contains(3), "Key 3 should still exist");
    TEST_ASSERT(cache.contains(4), "Key 4 should exist");

    // Access key 2 to make it recently used
    cache.get(2);
    // Add key 5 - should evict key 3 (LRU)
    cache.put(5, 50);
    TEST_ASSERT(!cache.contains(3), "Key 3 should be evicted");
    TEST_ASSERT(cache.contains(2), "Key 2 should still exist");
    TEST_ASSERT(cache.contains(4), "Key 4 should still exist");

    std::cout << "✓ PASSED\n";
}

/**
 * Test 3: Update existing key
 */
void testUpdateKey() {
    std::cout << "Test 3: Update Key... ";
    LRUCache<int, int> cache(3);

    cache.put(1, 100);
    cache.put(2, 200);
    
    // Update existing key
    cache.put(1, 999);
    TEST_ASSERT(cache.size() == 2, "Cache size should remain 2");
    
    auto value = cache.get(1);
    TEST_ASSERT(value.has_value() && value.value() == 999, "Value should be updated to 999");

    // Add 2 more items; inserting 4 should evict key 2 (the LRU after key 1 update)
    cache.put(3, 300);
    cache.put(4, 400);

    TEST_ASSERT(!cache.contains(2), "Key 2 should be evicted after inserting key 4");
    TEST_ASSERT(cache.contains(1), "Key 1 should remain after first eviction");
    TEST_ASSERT(cache.contains(3) && cache.contains(4), "Keys 3 and 4 should be present");

    // Next insert should evict the current LRU (key 1)
    cache.put(5, 500);
    TEST_ASSERT(!cache.contains(1), "Key 1 should be evicted after inserting key 5");
    TEST_ASSERT(cache.contains(3) && cache.contains(4) && cache.contains(5),
                "Keys 3, 4, and 5 should remain after second eviction");

    std::cout << "✓ PASSED\n";
}

/**
 * Test 4: Remove operation
 */
void testRemove() {
    std::cout << "Test 4: Remove Operation... ";
    LRUCache<int, int> cache(5);

    cache.put(1, 10);
    cache.put(2, 20);
    cache.put(3, 30);

    TEST_ASSERT(cache.remove(2), "Remove should return true for existing key");
    TEST_ASSERT(cache.size() == 2, "Cache size should be 2");
    TEST_ASSERT(!cache.contains(2), "Key 2 should not exist");
    TEST_ASSERT(!cache.remove(999), "Remove should return false for non-existent key");

    std::cout << "✓ PASSED\n";
}

/**
 * Test 5: Statistics tracking
 */
void testStatistics() {
    std::cout << "Test 5: Statistics... ";
    LRUCache<int, int> cache(3);

    cache.put(1, 10);
    cache.put(2, 20);
    cache.put(3, 30);

    // Generate hits and misses
    cache.get(1);  // hit
    cache.get(2);  // hit
    cache.get(999); // miss

    auto stats = cache.getStats();
    TEST_ASSERT(stats.hits >= 2, "Should have at least 2 hits");
    TEST_ASSERT(stats.misses >= 1, "Should have at least 1 miss");

    // Test eviction tracking
    cache.put(4, 40);  // causes eviction
    stats = cache.getStats();
    TEST_ASSERT(stats.evictions >= 1, "Should have at least 1 eviction");

    std::cout << "✓ PASSED\n";
}

/**
 * Test 6: Clear operation
 */
void testClear() {
    std::cout << "Test 6: Clear Operation... ";
    LRUCache<int, int> cache(5);

    cache.put(1, 10);
    cache.put(2, 20);
    cache.put(3, 30);
    TEST_ASSERT(cache.size() == 3, "Cache should have 3 items");

    cache.clear();
    TEST_ASSERT(cache.size() == 0, "Cache should be empty after clear");
    TEST_ASSERT(!cache.contains(1), "All keys should be removed");

    std::cout << "✓ PASSED\n";
}

/**
 * Test 7: Thread safety - concurrent reads
 */
void testConcurrentReads() {
    std::cout << "Test 7: Concurrent Reads... ";
    LRUCache<int, int> cache(1000);

    // Pre-populate cache
    for (int i = 0; i < 1000; ++i) {
        cache.put(i, i * 10);
    }

    // Spawn reader threads
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&cache]() {
            for (int i = 0; i < 10000; ++i) {
                int key = i % 1000;
                auto value = cache.get(key);
                // Value may or may not exist due to evictions, just check it doesn't crash
                (void)value;
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    std::cout << "✓ PASSED\n";
}

/**
 * Test 8: Thread safety - concurrent writes
 */
void testConcurrentWrites() {
    std::cout << "Test 8: Concurrent Writes... ";
    LRUCache<int, int> cache(5000);

    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&cache, t]() {
            for (int i = 0; i < 5000; ++i) {
                int key = (t * 5000 + i) % 10000;
                cache.put(key, i);
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    // Cache size should not exceed capacity
    TEST_ASSERT(cache.size() <= 5000, "Cache size should not exceed capacity");
    std::cout << "✓ PASSED\n";
}

/**
 * Test 9: Thread safety - mixed read/write
 */
void testConcurrentMixed() {
    std::cout << "Test 9: Concurrent Mixed Operations... ";
    LRUCache<int, int> cache(2000);

    std::vector<std::thread> threads;
    std::atomic<int> errorCount(0);

    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&cache, &errorCount, t]() {
            for (int i = 0; i < 2500; ++i) {
                int key = i % 1000;
                
                if (i % 3 == 0) {
                    // Read
                    auto value = cache.get(key);
                    (void)value;
                } else {
                    // Write
                    cache.put(key, i * t);
                }
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    // Cache invariants should hold
    TEST_ASSERT(cache.size() <= 2000, "Cache should not exceed capacity");
    std::cout << "✓ PASSED\n";
}

/**
 * Test 10: String keys and values
 */
void testStringKeyValue() {
    std::cout << "Test 10: String Keys/Values... ";
    LRUCache<std::string, std::string> cache(5);

    cache.put("key1", "value1");
    cache.put("key2", "value2");

    auto val = cache.get("key1");
    TEST_ASSERT(val.has_value() && val.value() == "value1", "String value should match");

    TEST_ASSERT(cache.contains("key2"), "String key should exist");
    TEST_ASSERT(!cache.contains("key3"), "Missing string key should not exist");

    std::cout << "✓ PASSED\n";
}

/**
 * Test 11: Edge case - capacity of 1
 */
void testCapacityOne() {
    std::cout << "Test 11: Capacity 1... ";
    LRUCache<int, int> cache(1);

    cache.put(1, 100);
    TEST_ASSERT(cache.size() == 1, "Cache should have 1 item");

    cache.put(2, 200);
    TEST_ASSERT(cache.size() == 1, "Cache should still have 1 item");
    TEST_ASSERT(!cache.contains(1), "Key 1 should be evicted");
    TEST_ASSERT(cache.contains(2), "Key 2 should exist");

    std::cout << "✓ PASSED\n";
}

/**
 * Test 12: Exception handling - invalid capacity
 */
void testInvalidCapacity() {
    std::cout << "Test 12: Invalid Capacity... ";
    try {
        LRUCache<int, int> cache(0);  // Should throw
        TEST_ASSERT(false, "Should throw for zero capacity");
    } catch (const std::invalid_argument&) {
        // Expected
    }
    std::cout << "✓ PASSED\n";
}

int main() {
    std::cout << "\n╔════════════════════════════════════════════════════════════════════════════════╗\n"
              << "║                  LRU Cache Unit Test Suite                                   ║\n"
              << "║                      12 Comprehensive Tests                                  ║\n"
              << "╚════════════════════════════════════════════════════════════════════════════════╝\n\n";

    try {
        // Single-threaded tests
        testBasicOperations();
        testLRUEviction();
        testUpdateKey();
        testRemove();
        testStatistics();
        testClear();
        testStringKeyValue();
        testCapacityOne();
        testInvalidCapacity();

        // Multi-threaded tests
        testConcurrentReads();
        testConcurrentWrites();
        testConcurrentMixed();

        std::cout << "\n" 
                  << "╔════════════════════════════════════════════════════════════════════════════════╗\n"
                  << "║                    ALL TESTS PASSED ✓                                        ║\n"
                  << "╚════════════════════════════════════════════════════════════════════════════════╝\n\n";

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ TEST SUITE FAILED: " << e.what() << "\n\n";
        return 1;
    }
}
