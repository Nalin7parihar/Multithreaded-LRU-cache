/**
 * @file sharded_lru_cache.h
 * @brief Sharded wrapper around LRUCache to reduce mutex contention.
 */

#ifndef SHARDED_LRU_CACHE_H
#define SHARDED_LRU_CACHE_H

#include "lru_cache.h"
#include <vector>
#include <functional>
#include <stdexcept>
#include <cstddef>

/**
 * @brief Sharded LRU cache. Splits the total capacity across N shards, each
 *        with its own mutex, to improve throughput under contention.
 *
 * @tparam Key   Key type (must be hashable)
 * @tparam Value Value type
 * @tparam NumShards Number of shards (compile-time constant)
 */
template <typename Key, typename Value, std::size_t NumShards = 8>
class ShardedLRUCache {
public:
    struct Stats {
        std::size_t hits;
        std::size_t misses;
        std::size_t evictions;
        double hit_rate;
    };

    explicit ShardedLRUCache(std::size_t totalCapacity)
        : hasher_(), totalCapacity_(totalCapacity) {
        if (totalCapacity_ == 0) {
            throw std::invalid_argument("Total cache capacity must be greater than 0");
        }
        const std::size_t perShard = (totalCapacity_ + NumShards - 1) / NumShards;
        shards_.reserve(NumShards);
        for (std::size_t i = 0; i < NumShards; ++i) {
            shards_.emplace_back(perShard);
        }
    }

    // Non-copyable
    ShardedLRUCache(const ShardedLRUCache&) = delete;
    ShardedLRUCache& operator=(const ShardedLRUCache&) = delete;

    // Movable
    ShardedLRUCache(ShardedLRUCache&&) noexcept = default;
    ShardedLRUCache& operator=(ShardedLRUCache&&) noexcept = default;

    std::optional<Value> get(const Key& key) {
        auto& shard = pickShard(key);
        return shard.get(key);
    }

    void put(const Key& key, const Value& value) {
        auto& shard = pickShard(key);
        shard.put(key, value);
    }

    bool contains(const Key& key) const {
        const auto& shard = pickShard(key);
        return shard.contains(key);
    }

    bool remove(const Key& key) {
        auto& shard = pickShard(key);
        return shard.remove(key);
    }

    void clear() {
        for (auto& shard : shards_) {
            shard.clear();
        }
    }

    std::size_t size() const {
        std::size_t total = 0;
        for (const auto& shard : shards_) {
            total += shard.size();
        }
        return total;
    }

    std::size_t capacity() const { return totalCapacity_; }

    Stats getStats() const {
        std::size_t hits = 0, misses = 0, evictions = 0;
        for (const auto& shard : shards_) {
            auto s = shard.getStats();
            hits += s.hits;
            misses += s.misses;
            evictions += s.evictions;
        }
        const double hit_rate = (hits + misses > 0)
            ? (static_cast<double>(hits) / static_cast<double>(hits + misses))
            : 0.0;
        return {hits, misses, evictions, hit_rate};
    }

    void resetStats() {
        for (auto& shard : shards_) {
            shard.resetStats();
        }
    }

private:
    LRUCache<Key, Value>& pickShard(const Key& key) {
        const std::size_t idx = hasher_(key) % NumShards;
        return shards_[idx];
    }

    const LRUCache<Key, Value>& pickShard(const Key& key) const {
        const std::size_t idx = hasher_(key) % NumShards;
        return shards_[idx];
    }

    std::hash<Key> hasher_;
    std::vector<LRUCache<Key, Value>> shards_;
    std::size_t totalCapacity_;
};

#endif // SHARDED_LRU_CACHE_H
