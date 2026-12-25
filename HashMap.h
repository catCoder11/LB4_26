#pragma once

#include <boost/container_hash/hash.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "List.h"

template <typename K, typename V>
class HashMap {
public:
    using value_type = std::pair<const K, V>;

private:
    using Bucket = List<value_type>;
    std::vector<Bucket> buckets_;
    boost::hash<K> hasher_;
    std::size_t size_ = 0;
    float max_load_ = 1.0f;

    std::size_t bucket_index(const K& key, std::size_t count) const { return hasher_(key) % count; }
    std::size_t required_buckets(std::size_t count) const {
        const auto needed = std::ceil(static_cast<long double>(count) / max_load_);
        if (needed > buckets_.max_size())
            throw std::length_error("HashMap: too many buckets");
        return std::max<std::size_t>(1, static_cast<std::size_t>(needed));
    }

public:
    template <bool IsConst>
    class Iterator {
        friend class HashMap;
        template <bool> friend class Iterator;
        using Map = std::conditional_t<IsConst, const HashMap, HashMap>;
        using Position = std::conditional_t<IsConst, typename Bucket::const_iterator,
                                           typename Bucket::iterator>;
        Map* map_ = nullptr;
        std::size_t index_ = 0;
        Position pos_;

        Iterator(Map* map, std::size_t index, Position pos) : map_(map), index_(index), pos_(pos) {}
        void skip_empty() {
            while (index_ < map_->bucket_count() && map_->buckets_[index_].empty())
                ++index_;
            pos_ = index_ < map_->bucket_count() ? map_->buckets_[index_].begin() : Position{};
        }

    public:
        using value_type = HashMap::value_type;
        using difference_type = std::ptrdiff_t;
        using iterator_category = std::forward_iterator_tag;
        using reference = std::conditional_t<IsConst, const value_type&, value_type&>;
        using pointer = std::conditional_t<IsConst, const value_type*, value_type*>;

        Iterator() = default;
        template <bool Other>
        requires (IsConst && !Other)
        Iterator(const Iterator<Other>& other) : map_(other.map_), index_(other.index_), pos_(other.pos_) {}

        reference operator*() const { return *pos_; }
        pointer operator->() const { return pos_.operator->(); }
        Iterator& operator++() {
            ++pos_;
            if (pos_ == map_->buckets_[index_].end()) {
                ++index_;
                skip_empty();
            }
            return *this;
        }
        Iterator operator++(int) {
            Iterator previous = *this;
            ++(*this);
            return previous;
        }

        template <bool Other>
        bool operator==(const Iterator<Other>& other) const {
            return map_ == other.map_ && index_ == other.index_
                && pos_ == other.pos_;
        }
    };

    using iterator = Iterator<false>;
    using const_iterator = Iterator<true>;

    HashMap() : HashMap(8) {}
    explicit HashMap(std::size_t count) : buckets_(count == 0 ? 1 : count) {}
    HashMap(const HashMap& other) = default;
    HashMap(HashMap&& other) noexcept
        : buckets_(std::move(other.buckets_)), hasher_(std::move(other.hasher_)),
          size_(std::exchange(other.size_, 0)), max_load_(other.max_load_) {}
    ~HashMap() = default;
    HashMap& operator=(const HashMap& other) {
        if (this != &other) {
            HashMap copy(other);
            *this = std::move(copy);
        }
        return *this;
    }
    HashMap& operator=(HashMap&& other) noexcept {
        if (this != &other) {
            buckets_ = std::move(other.buckets_);
            hasher_ = std::move(other.hasher_);
            size_ = std::exchange(other.size_, 0);
            max_load_ = other.max_load_;
        }
        return *this;
    }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    std::size_t bucket_count() const { return buckets_.size(); }
    float load_factor() const {
        return bucket_count() == 0 ? 0.0f : static_cast<float>(size_) / bucket_count();
    }
    float max_load_factor() const { return max_load_; }
    void max_load_factor(float value) {
        if (!(value > 0) || !std::isfinite(value))
            throw std::invalid_argument("HashMap: invalid max_load_factor");
        const float previous = max_load_;
        max_load_ = value;
        try {
            reserve(size_);
        } catch (...) {
            max_load_ = previous;
            throw;
        }
    }

    iterator begin() {
        iterator it(this, 0, {});
        it.skip_empty();
        return it;
    }
    iterator end() { return iterator(this, bucket_count(), {}); }
    const_iterator begin() const {
        const_iterator it(this, 0, {});
        it.skip_empty();
        return it;
    }
    const_iterator end() const { return const_iterator(this, bucket_count(), {}); }
    const_iterator cbegin() const { return begin(); }
    const_iterator cend() const { return end(); }

    iterator find(const K& key) { return find_in(*this, key); }
    const_iterator find(const K& key) const { return find_in(*this, key); }
    std::size_t count(const K& key) const { return find(key) != end() ? 1 : 0; }
    V& at(const K& key) {
        auto it = find(key);
        if (it == end()) throw std::out_of_range("HashMap::at: key not found");
        return it->second;
    }
    const V& at(const K& key) const {
        auto it = find(key);
        if (it == end()) throw std::out_of_range("HashMap::at: key not found");
        return it->second;
    }
    std::pair<iterator, bool> insert(const K& key, const V& value) {
        auto it = find(key);
        if (it != end()) return {it, false};
        return {add({key, value}), true};
    }
    V& operator[](const K& key) {
        auto it = find(key);
        if (it == end()) it = add({key, V{}});
        return it->second;
    }
    std::size_t erase(const K& key) {
        auto it = find(key);
        if (it == end()) return 0;
        buckets_[it.index_].erase(it.pos_);
        --size_;
        return 1;
    }
    void clear() {
        for (auto& bucket : buckets_) bucket.clear();
        size_ = 0;
    }
    void rehash(std::size_t count) {
        count = std::max(count, required_buckets(size_));
        if (count == bucket_count()) return;

        std::vector<Bucket> new_buckets(count);
        for (auto& bucket : buckets_) {
            for (auto& entry : bucket) {
                const auto index = bucket_index(entry.first, count);
                if constexpr (std::is_copy_constructible_v<value_type>)
                    new_buckets[index].push_back(entry);
                else
                    new_buckets[index].push_back(std::move(entry));
            }
        }
        buckets_.swap(new_buckets);
    }
    void reserve(std::size_t count) {
        const auto needed = required_buckets(count);
        if (needed > bucket_count()) rehash(needed);
    }

private:
    template <typename Map>
    static auto find_in(Map& map, const K& key) {
        if (map.empty()) return map.end();
        const auto index = map.bucket_index(key, map.bucket_count());
        auto& bucket = map.buckets_[index];
        for (auto it = bucket.begin(); it != bucket.end(); ++it) {
            if (it->first == key)
                return decltype(map.end())(&map, index, it);
        }
        return map.end();
    }
    // Копия пары сохраняет ключ и значение, если они взяты из таблицы до rehash.
    iterator add(value_type value) {
        const auto needed = required_buckets(size_ + 1);
        if (needed > bucket_count())
            rehash(std::max(needed, bucket_count() * 2));

        const auto index = bucket_index(value.first, bucket_count());
        auto& bucket = buckets_[index];
        auto pos = bucket.insert(bucket.end(), std::move(value));
        ++size_;
        return iterator(this, index, pos);
    }
};
