/**
 * @file lru_cache.h
 * @brief Thread-safe LRU Cache implementation using C++17 STL
 * 
 * Design Choices:
 * 1. std::unordered_map<K, V> for O(1) lookup - Fast access to cache entries
 * 2. std::list<K> for LRU ordering - O(1) insertion/deletion/reordering
 * 3. std::mutex for thread synchronization - Protects data consistency
 * 4. Template class - Type-safe, reusable across different key-value types
 * 5. RAII pattern - Automatic lock release via lock_guard
 */

#ifndef LRU_CACHE_H
#define LRU_CACHE_H

#include <unordered_map>
#include <list>
#include <mutex>
#include <optional>
#include <memory>
#include <stdexcept>

template <typename Key, typename Value>
class LRUCache {
private:
    // Type aliases for clarity
    using KeyValuePair = std::pair<Key, Value>;
    using ListIterator = typename std::list<KeyValuePair>::iterator;

    // Core data structures
    std::unordered_map<Key, ListIterator> cacheMap;  // Maps key -> iterator to linked list
    std::list<KeyValuePair> accessList;              // Doubly-linked list ordered by access time
    size_t maxCapacity;                               // Maximum cache entries
    mutable std::mutex cacheMutex;                    // Thread synchronization
    
    // Statistics tracking
    size_t hits;
    size_t misses;
    size_t evictions;

public:
    /**
     * @param capacity Maximum number of entries in cache
     * @throws std::invalid_argument if capacity is 0
     */
    explicit LRUCache(size_t capacity)
        : maxCapacity(capacity), hits(0), misses(0), evictions(0) {
        if (capacity == 0) {
            throw std::invalid_argument("Cache capacity must be greater than 0");
        }
    }

    // Delete copy operations (non-copyable due to mutex)
    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;

    // Allow move operations: reinitialize mutex and move containers/stats
    LRUCache(LRUCache&& other) noexcept
        : cacheMap(std::move(other.cacheMap)),
          accessList(std::move(other.accessList)),
          maxCapacity(other.maxCapacity),
          hits(other.hits),
          misses(other.misses),
          evictions(other.evictions) {}

    LRUCache& operator=(LRUCache&& other) noexcept {
        if (this != &other) {
            std::lock_guard<std::mutex> lock(cacheMutex);
            cacheMap = std::move(other.cacheMap);
            accessList = std::move(other.accessList);
            maxCapacity = other.maxCapacity;
            hits = other.hits;
            misses = other.misses;
            evictions = other.evictions;
        }
        return *this;
    }

    /**
     * Get value from cache
     * @param key The key to retrieve
     * @return std::optional containing value if found, std::nullopt otherwise
     * 
     * Implementation Details:
     * - Uses std::optional for safe value return (no throw on miss)
     * - Moves accessed item to front (most recently used)
     * - Thread-safe via scoped lock
     */
    std::optional<Value> get(const Key& key) {
        std::lock_guard<std::mutex> lock(cacheMutex);

        auto it = cacheMap.find(key);
        if (it == cacheMap.end()) {
            ++misses;
            return std::nullopt;  // Cache miss
        }

        // Move to front (mark as recently used)
        accessList.splice(accessList.begin(), accessList, it->second);
        ++hits;
        return it->second->second;  // Return the value
    }

    /**
     * Put key-value pair into cache
     * @param key The key to insert
     * @param value The value to store
     * 
     * Implementation Details:
     * - Updates existing key (moves to front)
     * - Evicts least recently used item if at capacity
     * - O(1) operation due to unordered_map and list
     */
    void put(const Key& key, const Value& value) {
        std::lock_guard<std::mutex> lock(cacheMutex);

        auto it = cacheMap.find(key);

        // Key already exists - update value and move to front
        if (it != cacheMap.end()) {
            it->second->second = value;
            accessList.splice(accessList.begin(), accessList, it->second);
            return;
        }

        // New key - check capacity
        if (cacheMap.size() >= maxCapacity) {
            // Evict LRU item (back of the list)
            const auto& lruKey = accessList.back().first;
            cacheMap.erase(lruKey);
            accessList.pop_back();
            ++evictions;
        }

        // Insert new item at front (most recently used)
        accessList.emplace_front(key, value);
        cacheMap[key] = accessList.begin();
    }

    /**
     * Check if key exists in cache (does not modify access order)
     * @param key The key to check
     * @return true if key exists, false otherwise
     */
    bool contains(const Key& key) const {
        std::lock_guard<std::mutex> lock(cacheMutex);
        return cacheMap.find(key) != cacheMap.end();
    }

    /**
     * Remove specific key from cache
     * @param key The key to remove
     * @return true if key existed and was removed, false otherwise
     */
    bool remove(const Key& key) {
        std::lock_guard<std::mutex> lock(cacheMutex);

        auto it = cacheMap.find(key);
        if (it == cacheMap.end()) {
            return false;
        }

        accessList.erase(it->second);
        cacheMap.erase(it);
        return true;
    }

    /**
     * Clear all entries from cache
     */
    void clear() {
        std::lock_guard<std::mutex> lock(cacheMutex);
        cacheMap.clear();
        accessList.clear();
    }

    /**
     * Get current number of entries
     * @return Number of items in cache
     */
    size_t size() const {
        std::lock_guard<std::mutex> lock(cacheMutex);
        return cacheMap.size();
    }

    /**
     * Get cache capacity
     * @return Maximum cache entries
     */
    size_t capacity() const {
        return maxCapacity;
    }

    /**
     * Get cache statistics
     * @return Tuple of (hits, misses, evictions, hit_rate)
     */
    struct Stats {
        size_t hits;
        size_t misses;
        size_t evictions;
        double hit_rate;
    };

    Stats getStats() const {
        std::lock_guard<std::mutex> lock(cacheMutex);
        double hit_rate = (hits + misses > 0) 
            ? (static_cast<double>(hits) / (hits + misses)) 
            : 0.0;
        return {hits, misses, evictions, hit_rate};
    }

    /**
     * Reset statistics counters
     */
    void resetStats() {
        std::lock_guard<std::mutex> lock(cacheMutex);
        hits = 0;
        misses = 0;
        evictions = 0;
    }

    /**
     * Destructor
     */
    ~LRUCache() = default;
};

#endif // LRU_CACHE_H
