#include <gtest/gtest.h>

#include <algorithm>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "HashMap.h"  // Подключает и List.h

namespace {

// Проверяем размер и связи между узлами в обоих направлениях.
void expectList(const List<int>& list, std::initializer_list<int> expected) {
    EXPECT_EQ(list.size(), expected.size());
    EXPECT_EQ(list.empty(), expected.size() == 0);

    auto forward = list.cbegin();
    auto backward = list.cend();
    for (int value : expected) {
        ASSERT_NE(forward, list.cend());
        EXPECT_EQ(*forward++, value);
    }
    EXPECT_EQ(forward, list.cend());

    for (auto it = std::rbegin(expected); it != std::rend(expected); ++it) {
        ASSERT_NE(backward, list.cbegin());
        EXPECT_EQ(*--backward, *it);
    }
    EXPECT_EQ(backward, list.cbegin());
}

TEST(ListTest, EmptyList) {
    List<int> list;
    expectList(list, {});
    EXPECT_EQ(list.begin(), list.end());
    EXPECT_THROW(list.front(), std::out_of_range);
    EXPECT_THROW(list.back(), std::out_of_range);
    EXPECT_THROW(list.pop_front(), std::out_of_range);
    EXPECT_THROW(list.pop_back(), std::out_of_range);
    EXPECT_THROW(list.erase(list.end()), std::out_of_range);
    const auto& view = list;
    EXPECT_THROW(view.front(), std::out_of_range);
    EXPECT_THROW(view.back(), std::out_of_range);
}

TEST(ListTest, Constructors) {
    expectList(List<int>(0), {});
    expectList(List<int>(3), {0, 0, 0});
    expectList(List<int>(3, 7), {7, 7, 7});
    expectList(List<int>{4, 1, 9}, {4, 1, 9});
}

TEST(ListTest, PushAndAccessBothEnds) {
    List<int> list;
    int value = 2;
    list.push_back(value);
    list.push_front(1);
    list.push_back(3);
    list.push_front(value);
    expectList(list, {2, 1, 2, 3});

    list.front() = 0;
    list.back() = 4;
    const auto& view = list;
    EXPECT_EQ(view.front(), 0);
    EXPECT_EQ(view.back(), 4);
    expectList(list, {0, 1, 2, 4});
}

TEST(ListTest, PopUntilEmpty) {
    List<int> list{1, 2, 3};
    EXPECT_EQ(list.pop_front(), 1);
    EXPECT_EQ(list.pop_back(), 3);
    expectList(list, {2});
    EXPECT_EQ(list.pop_back(), 2);
    expectList(list, {});
    list.push_front(4);
    EXPECT_EQ(list.pop_front(), 4);
    expectList(list, {});
}

TEST(ListTest, InsertAndEraseReturnIterators) {
    List<int> list{1, 3};
    int value = 2;
    auto middle = list.insert(std::next(list.cbegin()), value);
    ASSERT_NE(middle, list.end());
    EXPECT_EQ(*middle, 2);
    list.insert(list.begin(), 0);
    list.insert(list.end(), 4);
    expectList(list, {0, 1, 2, 3, 4});

    auto next = list.erase(middle);
    ASSERT_NE(next, list.end());
    EXPECT_EQ(*next, 3);
    list.erase(list.begin());
    EXPECT_EQ(list.erase(std::prev(list.end())), list.end());
    expectList(list, {1, 3});
}

TEST(ListTest, EraseLastElement) {
    List<int> list{5};
    auto next = list.erase(list.begin());
    EXPECT_EQ(next, list.end());
    expectList(list, {});
    list.insert(list.end(), 6);
    expectList(list, {6});
}

TEST(ListTest, ResizeAndClear) {
    List<int> list{1, 2};
    list.resize(4);
    expectList(list, {1, 2, 0, 0});
    list.resize(1);
    expectList(list, {1});
    list.resize(0);
    expectList(list, {});
    list.resize(3);
    list.clear();
    list.clear();
    expectList(list, {});
    list.push_back(7);
    expectList(list, {7});
}

TEST(ListTest, SwapWithFullAndEmptyLists) {
    List<int> a{1, 2}, b{3}, empty;
    a.swap(b);
    expectList(a, {3});
    expectList(b, {1, 2});
    empty.swap(b);
    expectList(empty, {1, 2});
    expectList(b, {});
}

TEST(ListTest, CopyConstructorAndAssignmentAreIndependent) {
    List<int> source{1, 2};
    List<int> copy(source);
    List<int> assigned{9};
    assigned = source;
    copy.front() = 3;
    assigned.back() = 4;
    source = source;
    expectList(source, {1, 2});
    expectList(copy, {3, 2});
    expectList(assigned, {1, 4});
}

TEST(ListTest, MoveConstructorAndAssignment) {
    List<int> source{1, 2};
    List<int> moved(std::move(source));
    expectList(moved, {1, 2});
    expectList(source, {});
    List<int> assigned{9};
    assigned = std::move(moved);
    expectList(assigned, {1, 2});
    expectList(moved, {});
    moved.push_front(5);
    expectList(moved, {5});
}

TEST(ListTest, IteratorsAndStandardAlgorithms) {
    static_assert(std::bidirectional_iterator<List<int>::iterator>);
    static_assert(std::bidirectional_iterator<List<int>::const_iterator>);
    static_assert(std::is_same_v<decltype(*std::declval<List<int>::const_iterator>()), const int&>);

    List<std::string> words{"a", "bb", "ccc"};
    auto it = words.begin();
    List<std::string>::const_iterator first = it;
    EXPECT_EQ(it++, first);
    EXPECT_EQ(it->size(), 2u);
    EXPECT_EQ(*++it, "ccc");
    EXPECT_EQ(*it--, "ccc");
    it->append("!");
    EXPECT_EQ(*--it, "a");
    EXPECT_EQ(first->size(), 1u);

    std::reverse(words.begin(), words.end());
    const auto& view = words;
    EXPECT_EQ(view.front(), "ccc");
    EXPECT_EQ(view.back(), "a");
    EXPECT_EQ(std::find(view.begin(), view.end(), "bb!"), std::next(view.cbegin()));
}

TEST(ListTest, DestructorReleasesElements) {
    auto value = std::make_shared<int>(42);
    {
        List<std::shared_ptr<int>> list;
        list.push_back(value);
        EXPECT_EQ(value.use_count(), 2);
    }
    EXPECT_EQ(value.use_count(), 1);
}

// У разных ключей одинаковый хеш, поэтому они всегда попадают в один бакет.
struct CollisionKey {
    int id;
    bool operator==(const CollisionKey&) const = default;
    friend std::size_t hash_value(const CollisionKey&) { return 1; }
};

TEST(HashMapTest, EmptyTable) {
    HashMap<int, int> table;
    EXPECT_TRUE(table.empty());
    EXPECT_EQ(table.size(), 0u);
    EXPECT_GT(table.bucket_count(), 0u);
    EXPECT_FLOAT_EQ(table.load_factor(), 0.0f);
    EXPECT_EQ(table.begin(), table.end());
    EXPECT_EQ(table.cbegin(), table.cend());
    EXPECT_EQ(table.find(5), table.end());
    EXPECT_EQ(table.count(5), 0u);
    EXPECT_EQ(table.erase(5), 0u);
    EXPECT_THROW(table.at(5), std::out_of_range);
    EXPECT_THROW(std::as_const(table).at(5), std::out_of_range);
    EXPECT_TRUE(table.empty());
}

TEST(HashMapTest, ZeroBucketsAndLastElement) {
    HashMap<int, int> table(0);
    table[1] = 10;
    EXPECT_EQ(table.at(1), 10);
    EXPECT_EQ(table.erase(1), 1u);
    EXPECT_TRUE(table.empty());
    EXPECT_EQ(table.begin(), table.end());
    EXPECT_EQ(table.erase(1), 0u);
    table[2] = 20;
    EXPECT_EQ(table.at(2), 20);
}

TEST(HashMapTest, InsertRejectsDuplicate) {
    HashMap<std::string, int> table;
    auto [first, inserted] = table.insert("one", 1);
    ASSERT_TRUE(inserted);
    ASSERT_NE(first, table.end());
    EXPECT_EQ(first->first, "one");
    auto [second, repeated] = table.insert("one", 99);
    EXPECT_FALSE(repeated);
    ASSERT_EQ(second, first);
    EXPECT_EQ(second->second, 1);
    EXPECT_EQ(table.size(), 1u);
    EXPECT_EQ(table.count("one"), 1u);
}

TEST(HashMapTest, SubscriptFindAndAt) {
    HashMap<int, std::string> table;
    EXPECT_EQ(table[5], "");
    table[5] = "abc";
    table.at(5) += "d";
    auto it = table.find(5);
    ASSERT_NE(it, table.end());
    EXPECT_EQ(it->second, "abcd");
    it->second = "updated";

    const auto& view = table;
    EXPECT_EQ(view.at(5), "updated");
    EXPECT_EQ(view.find(5), it);
    EXPECT_EQ(view.find(6), view.end());
    EXPECT_THROW(view.at(6), std::out_of_range);
    EXPECT_EQ(view.size(), 1u);
}

TEST(HashMapTest, CollisionsAndCustomKeys) {
    HashMap<CollisionKey, int> table;
    for (int id = 1; id <= 5; ++id)
        ASSERT_TRUE(table.insert({id}, id * 10).second);

    EXPECT_FALSE(table.insert({3}, 100).second);
    EXPECT_EQ(table.at({3}), 30);
    EXPECT_EQ(table.erase({3}), 1u);
    EXPECT_EQ(table.count({3}), 0u);
    EXPECT_EQ(table.find({3}), table.end());
    table.rehash(31);
    EXPECT_EQ(table.size(), 4u);
    for (int id : {1, 2, 4, 5})
        EXPECT_EQ(table.at({id}), id * 10);
}

TEST(HashMapTest, IteratorsVisitEveryEntryOnce) {
    using Table = HashMap<int, int>;
    static_assert(std::forward_iterator<Table::iterator>);
    static_assert(std::forward_iterator<Table::const_iterator>);
    static_assert(std::is_same_v<Table::value_type, std::pair<const int, int>>);
    static_assert(std::is_same_v<Table::const_iterator::reference, const Table::value_type&>);

    Table table(16);
    const std::map<int, int> expected{{1, 10}, {17, 20}, {7, 30}, {14, 40}};
    for (const auto& [key, value] : expected) table[key] = value - 1;
    for (auto& entry : table) ++entry.second;

    // Порядок обхода зависит от хеша и количества бакетов.
    std::map<int, int> visited;
    Table::const_iterator first = table.begin();
    EXPECT_EQ(first, table.cbegin());
    for (auto it = table.cbegin(); it != table.cend(); ) {
        auto current = it++;
        ASSERT_TRUE(visited.emplace(current->first, current->second).second);
    }
    EXPECT_EQ(visited, expected);
}

TEST(HashMapTest, ClearAndReuse) {
    HashMap<int, int> table;
    table[1] = 10;
    table[2] = 20;
    table.clear();
    table.clear();
    EXPECT_TRUE(table.empty());
    EXPECT_EQ(table.size(), 0u);
    EXPECT_EQ(table.count(1), 0u);
    EXPECT_EQ(table.begin(), table.end());
    table[1] = 30;
    EXPECT_EQ(table.at(1), 30);
}

TEST(HashMapTest, LoadFactors) {
    HashMap<int, int> table(4);
    EXPECT_EQ(table.bucket_count(), 4u);
    table[1] = 10;
    table[2] = 20;
    EXPECT_FLOAT_EQ(table.load_factor(), 0.5f);
    table.max_load_factor(0.25f);
    EXPECT_FLOAT_EQ(table.max_load_factor(), 0.25f);
    EXPECT_LE(table.load_factor(), table.max_load_factor());
    EXPECT_EQ(table.at(1), 10);
    EXPECT_EQ(table.at(2), 20);
}

TEST(HashMapTest, InvalidMaxLoadFactor) {
    HashMap<int, int> table;
    const float previous = table.max_load_factor();
    EXPECT_THROW(table.max_load_factor(0), std::invalid_argument);
    EXPECT_THROW(table.max_load_factor(-1), std::invalid_argument);
    EXPECT_THROW(table.max_load_factor(std::numeric_limits<float>::infinity()), std::invalid_argument);
    EXPECT_THROW(table.max_load_factor(std::numeric_limits<float>::quiet_NaN()), std::invalid_argument);
    EXPECT_FLOAT_EQ(table.max_load_factor(), previous);
}

TEST(HashMapTest, AutomaticRehashPreservesValues) {
    HashMap<int, int> table(4);
    table.max_load_factor(0.5f);
    table.insert(1, 10);
    table.insert(2, 20);
    EXPECT_EQ(table.bucket_count(), 4u);
    table.insert(3, 30);
    EXPECT_GT(table.bucket_count(), 4u);

    for (int i = 4; i <= 100; ++i) {
        table[i] = i * 10;
        EXPECT_LE(table.load_factor(), table.max_load_factor());
    }
    EXPECT_EQ(table.size(), 100u);
    for (int i = 1; i <= 100; ++i)
        EXPECT_EQ(table.at(i), i * 10);
}

TEST(HashMapTest, ExplicitRehashGrowsAndShrinks) {
    HashMap<int, int> table(8);
    for (int i = 0; i < 6; ++i) table[i] = i * i;
    table.rehash(32);
    EXPECT_EQ(table.bucket_count(), 32u);
    for (int i = 0; i < 6; ++i) EXPECT_EQ(table.at(i), i * i);

    table.rehash(1);
    EXPECT_LT(table.bucket_count(), 32u);
    EXPECT_LE(table.load_factor(), table.max_load_factor());
    EXPECT_EQ(table.size(), 6u);
    for (int i = 0; i < 6; ++i) EXPECT_EQ(table.at(i), i * i);
}

TEST(HashMapTest, ReserveAccountsForMaxLoadFactor) {
    HashMap<int, int> table(2);
    table.max_load_factor(0.5f);
    table[0] = 42;
    table.reserve(25);
    const auto buckets = table.bucket_count();
    EXPECT_GE(buckets, 50u);
    for (int i = 1; i < 25; ++i) table[i] = i;
    EXPECT_EQ(table.bucket_count(), buckets);
    EXPECT_EQ(table.at(0), 42);
    EXPECT_EQ(table.size(), 25u);
}

TEST(HashMapTest, CopyConstructorAndAssignmentAreIndependent) {
    HashMap<int, int> source;
    source.max_load_factor(0.5f);
    source[1] = 10;
    source[2] = 20;
    HashMap<int, int> copy(source);
    HashMap<int, int> assigned;
    assigned[9] = 90;
    assigned = source;
    source = source;
    copy.at(1) = 11;
    assigned.erase(2);
    EXPECT_EQ(source.at(1), 10);
    EXPECT_EQ(source.at(2), 20);
    EXPECT_EQ(copy.at(2), 20);
    EXPECT_EQ(assigned.at(1), 10);
    EXPECT_EQ(assigned.count(9), 0u);
    EXPECT_EQ(assigned.size(), 1u);
    EXPECT_FLOAT_EQ(copy.max_load_factor(), 0.5f);
    EXPECT_FLOAT_EQ(assigned.max_load_factor(), 0.5f);
}

TEST(HashMapTest, MoveConstructorAndAssignment) {
    HashMap<int, int> source;
    source.max_load_factor(0.5f);
    source[1] = 10;
    source[2] = 20;
    HashMap<int, int> moved(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(moved.size(), 2u);
    EXPECT_EQ(moved.at(1), 10);
    source[3] = 30;
    EXPECT_EQ(source.at(3), 30);

    HashMap<int, int> assigned;
    assigned[9] = 90;
    assigned = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(moved.begin(), moved.end());
    EXPECT_EQ(assigned.size(), 2u);
    EXPECT_EQ(assigned.count(9), 0u);
    EXPECT_EQ(assigned.at(1), 10);
    EXPECT_EQ(assigned.at(2), 20);
    EXPECT_FLOAT_EQ(assigned.max_load_factor(), 0.5f);
}

TEST(HashMapTest, DestructorReleasesValues) {
    auto value = std::make_shared<int>(42);
    {
        HashMap<int, std::shared_ptr<int>> table;
        table.insert(1, value);
        EXPECT_EQ(value.use_count(), 2);
    }
    EXPECT_EQ(value.use_count(), 1);
}

}  // namespace
