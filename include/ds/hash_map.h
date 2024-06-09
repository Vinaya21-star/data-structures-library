#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

namespace ds {

// Unordered key-value map using separate chaining: each bucket holds a short
// list of the entries whose hash selects it, and the number of buckets doubles
// as the map fills up.
template <typename K, typename V, typename Hash = std::hash<K>>
class HashMap {
 public:
  HashMap() : buckets_(8) {}

  HashMap(const HashMap&) = default;
  HashMap& operator=(const HashMap&) = default;

  // The default moves would leave the source with no buckets at all, and the
  // next lookup in it would divide by zero. Swapping with a new map leaves the
  // source empty and usable.
  HashMap(HashMap&& other) : HashMap() { swap(other); }
  HashMap& operator=(HashMap&& other) {
    HashMap taken(std::move(other));
    swap(taken);
    return *this;
  }

  // Returns true if the key is new. If it exists, replaces its value and
  // returns false. May invalidate pointers returned by find.
  bool insert(const K& key, V value) {
    if (V* existing = find(key)) {
      *existing = std::move(value);
      return false;
    }
    // Keep at most 0.75 entries per bucket, so that lists stay short.
    if ((size_ + 1) * 4 > buckets_.size() * 3) {
      rehash(buckets_.size() * 2);
    }
    buckets_[bucket_of(key)].emplace_back(key, std::move(value));
    ++size_;
    return true;
  }

  // Returns nullptr when the key is missing. Never inserts.
  const V* find(const K& key) const {
    for (const Entry& entry : buckets_[bucket_of(key)]) {
      if (entry.first == key) {
        return &entry.second;
      }
    }
    return nullptr;
  }

  V* find(const K& key) {
    // Safe: *this is not const here, so the value found is not const either.
    return const_cast<V*>(std::as_const(*this).find(key));
  }

  // Returns false when the key is missing. May invalidate pointers returned by
  // find.
  bool erase(const K& key) {
    Bucket& bucket = buckets_[bucket_of(key)];
    for (Entry& entry : bucket) {
      if (entry.first == key) {
        // Order inside a bucket does not matter, so fill the gap with the last
        // entry instead of shifting everything after it.
        if (&entry != &bucket.back()) {
          entry = std::move(bucket.back());
        }
        bucket.pop_back();
        --size_;
        return true;
      }
    }
    return false;
  }

  std::size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }

 private:
  using Entry = std::pair<K, V>;
  using Bucket = std::vector<Entry>;

  void swap(HashMap& other) {
    std::swap(buckets_, other.buckets_);
    std::swap(size_, other.size_);
    std::swap(hash_, other.hash_);
  }

  std::size_t bucket_of(const K& key) const {
    // The bucket count is a power of two, so "hash % count" would use only the
    // low bits of the hash. std::hash<int> returns the number itself, and keys
    // such as multiples of 1024 would then share a few buckets. Multiplying by
    // a large odd constant (2^64 / golden ratio) carries every low bit into the
    // upper half, which is the half used. The xor first brings in the high bits.
    std::uint64_t hash = hash_(key);
    hash ^= hash >> 32;
    hash *= 0x9E3779B97F4A7C15;
    return (hash >> 32) % buckets_.size();
  }

  // Every entry has to move, because its bucket depends on the bucket count.
  // Doubling makes that rare enough for insert to stay O(1) on average.
  void rehash(std::size_t new_count) {
    std::vector<Bucket> old_buckets(new_count);
    std::swap(buckets_, old_buckets);
    for (Bucket& bucket : old_buckets) {
      for (Entry& entry : bucket) {
        buckets_[bucket_of(entry.first)].push_back(std::move(entry));
      }
    }
  }

  std::vector<Bucket> buckets_;
  std::size_t size_ = 0;
  Hash hash_;
};

}  // namespace ds
