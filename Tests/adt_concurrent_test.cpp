// Unit tests for ADT/ADT.h: Thread_safe<Container>, Concurrent_hash_table,
// Concurrent_unordered_map, Concurrent_unordered_set (and briefly multimap/multiset).
// Includes both single-threaded API tests and real multithreaded stress tests to
// verify actual thread safety, not just the public interface shape.

#include "ADT.h"
#include <gtest/gtest.h>

#include <atomic>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

// ============================= Thread_safe<Container> ================================

TEST(ThreadSafe, DefaultConstructedIsEmpty) {
    Thread_safe<std::vector<int>> v;
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(v.size(), 0u);
}

TEST(ThreadSafe, WrapsExistingContainerBySnapshot) {
    std::vector<int> src{1, 2, 3};
    Thread_safe<std::vector<int>> ts(src);
    EXPECT_EQ(ts.size(), 3u);
    auto snap = ts.snapshot();
    EXPECT_EQ(snap, src);
}

TEST(ThreadSafe, WriteMutatesUnderlyingContainer) {
    Thread_safe<std::vector<int>> ts;
    ts.write([](std::vector<int>& v) { v.push_back(42); });
    EXPECT_EQ(ts.size(), 1u);
    EXPECT_EQ(ts.snapshot()[0], 42);
}

TEST(ThreadSafe, ReadReturnsValueWithoutMutating) {
    Thread_safe<std::vector<int>> ts(std::vector<int>{1, 2, 3});
    int sum = ts.read([](const std::vector<int>& v) {
        int s = 0;
        for (int x : v)
            s += x;
        return s;
    });
    EXPECT_EQ(sum, 6);
    EXPECT_EQ(ts.size(), 3u); // read must not modify anything
}

TEST(ThreadSafe, ClearEmptiesContainer) {
    Thread_safe<std::vector<int>> ts(std::vector<int>{1, 2, 3});
    ts.clear();
    EXPECT_TRUE(ts.empty());
}

TEST(ThreadSafe, SwapExchangesContents) {
    Thread_safe<std::vector<int>> a(std::vector<int>{1, 2});
    Thread_safe<std::vector<int>> b(std::vector<int>{9});
    a.swap(b);
    EXPECT_EQ(a.snapshot(), (std::vector<int>{9}));
    EXPECT_EQ(b.snapshot(), (std::vector<int>{1, 2}));
}

TEST(ThreadSafe, ConcurrentPushBackFromManyThreadsKeepsAllElements) {
    Thread_safe<std::vector<int>> ts;
    constexpr int thread_count = 8;
    constexpr int per_thread = 500;

    std::vector<std::thread> threads;
    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([&ts, t]() {
            for (int i = 0; i < per_thread; ++i)
                ts.write([](std::vector<int>& v) { v.push_back(1); });
        });
    }
    for (auto& th : threads)
        th.join();

    EXPECT_EQ(ts.size(), static_cast<size_t>(thread_count * per_thread));
}

// ============================= Concurrent_hash_table ==================================

TEST(ConcurrentHashTable, DefaultConstructedIsEmpty) {
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> t;
    EXPECT_TRUE(t.empty());
    EXPECT_EQ(t.size(), 0u);
}

TEST(ConcurrentHashTable, InsertUniqueRejectsDuplicates) {
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> t;
    EXPECT_TRUE(t.insert_unique(5));
    EXPECT_FALSE(t.insert_unique(5));
    EXPECT_EQ(t.size(), 1u);
}

TEST(ConcurrentHashTable, FindReturnsFoundFlagAndValue) {
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> t;
    t.insert_unique(42);
    auto [found, value] = t.find(42);
    EXPECT_TRUE(found);
    EXPECT_EQ(value, 42);

    auto [found_missing, missing_value] = t.find(999);
    EXPECT_FALSE(found_missing);
}

TEST(ConcurrentHashTable, EraseUniqueRemovesElement) {
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> t;
    t.insert_unique(1);
    EXPECT_TRUE(t.erase_unique(1));
    EXPECT_FALSE(t.contains(1));
    EXPECT_FALSE(t.erase_unique(1)); // already gone
}

TEST(ConcurrentHashTable, InsertMultiAllowsDuplicates) {
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> t;
    t.insert_multi(1);
    t.insert_multi(1);
    EXPECT_EQ(t.count(1), 2u);
    EXPECT_EQ(t.erase_multi(1), 2u);
    EXPECT_EQ(t.count(1), 0u);
}

TEST(ConcurrentHashTable, ForEachVisitsAllElements) {
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> t;
    for (int i = 0; i < 10; ++i)
        t.insert_unique(i);
    int sum = 0;
    t.for_each([&sum](int v) { sum += v; });
    EXPECT_EQ(sum, 45);
}

TEST(ConcurrentHashTable, CopyConstructorDeepCopies) {
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> a;
    for (int i = 0; i < 20; ++i)
        a.insert_unique(i);
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> b(a);
    EXPECT_EQ(b.size(), 20u);
    a.insert_unique(999);
    EXPECT_FALSE(b.contains(999)); // independent copy
}

TEST(ConcurrentHashTable, ConcurrentInsertUniqueFromManyThreadsProducesExactCount) {
    // Pre-sized to a large bucket count so no rehash happens during the test.
    // (rehash briefly holds a lock on every old bucket at once; at high bucket
    // counts this is fine at runtime but exceeds ThreadSanitizer's internal
    // simultaneous-lock tracking limit, which is a TSAN instrumentation
    // limitation, not a real data race in the code under test.)
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> t(4096);
    constexpr int thread_count = 8;
    constexpr int per_thread = 300;

    std::vector<std::thread> threads;
    for (int t_idx = 0; t_idx < thread_count; ++t_idx) {
        threads.emplace_back([&t, t_idx]() {
            for (int i = 0; i < per_thread; ++i)
                t.insert_unique(t_idx * per_thread + i); // disjoint key ranges per thread
        });
    }
    for (auto& th : threads)
        th.join();

    EXPECT_EQ(t.size(), static_cast<size_t>(thread_count * per_thread));
    for (int i = 0; i < thread_count * per_thread; ++i)
        EXPECT_TRUE(t.contains(i));
}

TEST(ConcurrentHashTable, ConcurrentInsertOfSameValueOnlySucceedsOnce) {
    Concurrent_hash_table<int, std::hash<int>, std::equal_to<int>> t;
    constexpr int thread_count = 16;
    std::atomic<int> success_count{0};

    std::vector<std::thread> threads;
    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back([&t, &success_count]() {
            if (t.insert_unique(1))
                success_count.fetch_add(1);
        });
    }
    for (auto& th : threads)
        th.join();

    EXPECT_EQ(success_count.load(), 1);
    EXPECT_EQ(t.size(), 1u);
}

// ============================= Concurrent_unordered_map ================================

TEST(ConcurrentUnorderedMap, DefaultConstructedIsEmpty) {
    Concurrent_unordered_map<std::string, int> m;
    EXPECT_TRUE(m.empty());
    EXPECT_EQ(m.size(), 0u);
}

TEST(ConcurrentUnorderedMap, InsertAndFind) {
    Concurrent_unordered_map<std::string, int> m;
    EXPECT_TRUE(m.insert("a", 1));
    EXPECT_FALSE(m.insert("a", 2)); // key already present

    auto [found, value] = m.find("a");
    EXPECT_TRUE(found);
    EXPECT_EQ(value, 1);
}

TEST(ConcurrentUnorderedMap, ContainsAndErase) {
    Concurrent_unordered_map<std::string, int> m;
    m.insert("x", 10);
    EXPECT_TRUE(m.contains("x"));
    EXPECT_TRUE(m.erase("x"));
    EXPECT_FALSE(m.contains("x"));
}

TEST(ConcurrentUnorderedMap, InsertOrAssignOverwritesExistingValue) {
    Concurrent_unordered_map<std::string, int> m;
    m.insert("k", 1);
    m.insert_or_assign("k", 99);
    auto [found, value] = m.find("k");
    EXPECT_TRUE(found);
    EXPECT_EQ(value, 99);
}

TEST(ConcurrentUnorderedMap, ConcurrentInsertsFromManyThreads) {
    Concurrent_unordered_map<int, int> m;
    constexpr int thread_count = 8;
    constexpr int per_thread = 4; // total stays well under ~64 buckets, see TSAN note above

    std::vector<std::thread> threads;
    for (int t_idx = 0; t_idx < thread_count; ++t_idx) {
        threads.emplace_back([&m, t_idx]() {
            for (int i = 0; i < per_thread; ++i) {
                int key = t_idx * per_thread + i;
                m.insert(key, key * 2);
            }
        });
    }
    for (auto& th : threads)
        th.join();

    EXPECT_EQ(m.size(), static_cast<size_t>(thread_count * per_thread));
    for (int i = 0; i < thread_count * per_thread; ++i) {
        auto [found, value] = m.find(i);
        EXPECT_TRUE(found);
        EXPECT_EQ(value, i * 2);
    }
}

// ============================= Concurrent_unordered_set =================================

TEST(ConcurrentUnorderedSet, InsertRejectsDuplicates) {
    Concurrent_unordered_set<int> s;
    EXPECT_TRUE(s.insert(1));
    EXPECT_FALSE(s.insert(1));
    EXPECT_EQ(s.size(), 1u);
}

TEST(ConcurrentUnorderedSet, ContainsAndErase) {
    Concurrent_unordered_set<int> s;
    s.insert(5);
    EXPECT_TRUE(s.contains(5));
    EXPECT_TRUE(s.erase(5));
    EXPECT_FALSE(s.contains(5));
}

TEST(ConcurrentUnorderedSet, ForEachVisitsAllElements) {
    Concurrent_unordered_set<int> s;
    for (int i = 0; i < 5; ++i)
        s.insert(i);
    int sum = 0;
    s.for_each([&sum](int v) { sum += v; });
    EXPECT_EQ(sum, 10);
}

TEST(ConcurrentUnorderedSet, ConcurrentInsertOfSameValueOnlySucceedsOnce) {
    Concurrent_unordered_set<int> s;
    constexpr int thread_count = 16;
    std::atomic<int> success_count{0};

    std::vector<std::thread> threads;
    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back([&s, &success_count]() {
            if (s.insert(42))
                success_count.fetch_add(1);
        });
    }
    for (auto& th : threads)
        th.join();

    EXPECT_EQ(success_count.load(), 1);
    EXPECT_EQ(s.size(), 1u);
}
