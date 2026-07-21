// Unit tests for ADT/ADT.h: Hash_table (low-level engine), Unordered_map,
// Unordered_multimap, Unordered_set, Unordered_multiset.

#include "ADT.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

// ============================= Hash_table (low-level) ==============================

TEST(HashTable, DefaultConstructedIsEmpty) {
	Hash_table<int, std::hash<int>, std::equal_to<int>> t;
	EXPECT_TRUE(t.empty());
	EXPECT_EQ(t.size(), 0u);
}

TEST(HashTable, InsertUniqueRejectsDuplicates) {
	Hash_table<int, std::hash<int>, std::equal_to<int>> t;
	auto [it1, ok1] = t.insert_unique(5);
	EXPECT_TRUE(ok1);
	auto [it2, ok2] = t.insert_unique(5);
	EXPECT_FALSE(ok2);
	EXPECT_EQ(t.size(), 1u);
}

TEST(HashTable, InsertMultiAllowsDuplicates) {
	Hash_table<int, std::hash<int>, std::equal_to<int>> t;
	t.insert_multi(1);
	t.insert_multi(1);
	t.insert_multi(2);
	EXPECT_EQ(t.size(), 3u);
}

TEST(HashTable, FindLocatesInsertedValue) {
	Hash_table<int, std::hash<int>, std::equal_to<int>> t;
	t.insert_unique(42);
	auto it = t.find(42);
	ASSERT_NE(it, t.end());
	EXPECT_EQ(*it, 42);
	EXPECT_EQ(t.find(999), t.end());
}

TEST(HashTable, RehashGrowsBucketCount) {
	Hash_table<int, std::hash<int>, std::equal_to<int>> t(4);
	size_t before = t.bucket_count();
	t.rehash(1000);
	EXPECT_GE(t.bucket_count(), 1000u);
	EXPECT_GE(t.bucket_count(), before);
}

TEST(HashTable, AutomaticallyGrowsUnderLoad) {
	Hash_table<int, std::hash<int>, std::equal_to<int>> t(4);
	for (int i = 0; i < 500; ++i)
		t.insert_unique(i);
	EXPECT_EQ(t.size(), 500u);
	EXPECT_LE(t.load_factor(), t.max_load_factor() + 0.01f);
	for (int i = 0; i < 500; ++i)
		EXPECT_NE(t.find(i), t.end());
}

TEST(HashTable, CopyConstructorDeepCopiesAllNodes) {
	Hash_table<int, std::hash<int>, std::equal_to<int>> a;
	for (int i = 0; i < 50; ++i)
		a.insert_unique(i);
	Hash_table<int, std::hash<int>, std::equal_to<int>> b(a);
	EXPECT_EQ(b.size(), 50u);
	for (int i = 0; i < 50; ++i)
		EXPECT_NE(b.find(i), b.end());
	// Mutating a must not affect the independent copy b.
	a.insert_unique(999);
	EXPECT_EQ(b.find(999), b.end());
}

TEST(HashTable, ClearRemovesAllElements) {
	Hash_table<int, std::hash<int>, std::equal_to<int>> t;
	t.insert_unique(1);
	t.insert_unique(2);
	t.clear();
	EXPECT_TRUE(t.empty());
	EXPECT_EQ(t.size(), 0u);
}

// ============================= Unordered_map =========================================

TEST(UnorderedMap, DefaultConstructedIsEmpty) {
	Unordered_map<std::string, int> m;
	EXPECT_TRUE(m.empty());
	EXPECT_EQ(m.size(), 0u);
}

TEST(UnorderedMap, OperatorBracketInsertsAndUpdates) {
	Unordered_map<std::string, int> m;
	m["a"] = 1;
	m["b"] = 2;
	EXPECT_EQ(m.size(), 2u);
	m["a"] = 100;
	EXPECT_EQ(m["a"], 100);
	EXPECT_EQ(m.size(), 2u);
}

TEST(UnorderedMap, AtThrowsForMissingKey) {
	Unordered_map<std::string, int> m{{"x", 1}};
	EXPECT_EQ(m.at("x"), 1);
	EXPECT_THROW(m.at("missing"), std::out_of_range);
}

TEST(UnorderedMap, FindContainsCount) {
	Unordered_map<int, std::string> m{{1, "one"}, {2, "two"}};
	EXPECT_TRUE(m.contains(1));
	EXPECT_FALSE(m.contains(3));
	EXPECT_EQ(m.count(1), 1u);
	EXPECT_EQ(m.count(3), 0u);
}

TEST(UnorderedMap, EraseByKeyAndByIterator) {
	Unordered_map<int, int> m{{1, 10}, {2, 20}, {3, 30}};
	EXPECT_EQ(m.erase(2), 1u);
	EXPECT_FALSE(m.contains(2));
	EXPECT_EQ(m.size(), 2u);

	auto it = m.find(1);
	m.erase(it);
	EXPECT_FALSE(m.contains(1));
}

TEST(UnorderedMap, InsertOrAssignAndTryEmplace) {
	Unordered_map<int, std::string> m{{1, "old"}};
	m.insert_or_assign(1, std::string("new"));
	EXPECT_EQ(m.at(1), "new");

	m.try_emplace(1, "ignored");
	EXPECT_EQ(m.at(1), "new"); // must stay unchanged, key already existed

	m.try_emplace(2, "added");
	EXPECT_EQ(m.at(2), "added");
}

TEST(UnorderedMap, HandlesManyInsertionsWithoutLoss) {
	Unordered_map<int, int> m;
	for (int i = 0; i < 1000; ++i)
		m[i] = i * i;
	EXPECT_EQ(m.size(), 1000u);
	for (int i = 0; i < 1000; ++i)
		EXPECT_EQ(m.at(i), i * i);
}

TEST(UnorderedMap, CopyConstructorIsIndependent) {
	Unordered_map<int, int> a{{1, 1}, {2, 2}};
	Unordered_map<int, int> b(a);
	b[3] = 3;
	EXPECT_EQ(a.size(), 2u);
	EXPECT_EQ(b.size(), 3u);
}

TEST(UnorderedMap, IterationCoversAllElementsExactlyOnce) {
	Unordered_map<int, int> m{{1, 10}, {2, 20}, {3, 30}};
	std::vector<int> keys;
	for (auto& [k, v] : m)
		keys.push_back(k);
	std::sort(keys.begin(), keys.end());
	EXPECT_EQ(keys, (std::vector<int>{1, 2, 3}));
}

// ============================= Unordered_multimap ====================================

TEST(UnorderedMultimap, AllowsDuplicateKeys) {
	Unordered_multimap<int, std::string> mm;
	mm.insert({1, "a"});
	mm.insert({1, "b"});
	mm.insert({2, "c"});
	EXPECT_EQ(mm.size(), 3u);
	EXPECT_EQ(mm.count(1), 2u);
}

TEST(UnorderedMultimap, EqualRangeCoversAllValuesForKey) {
	Unordered_multimap<int, int> mm;
	mm.insert({1, 10});
	mm.insert({1, 20});
	mm.insert({2, 30});
	auto range = mm.equal_range(1);
	int count = 0;
	for (auto it = range.first; it != range.second; ++it)
		++count;
	EXPECT_EQ(count, 2);
}

TEST(UnorderedMultimap, EraseByKeyRemovesAllMatches) {
	Unordered_multimap<int, int> mm;
	mm.insert({1, 1});
	mm.insert({1, 2});
	mm.insert({2, 3});
	size_t removed = mm.erase(1);
	EXPECT_EQ(removed, 2u);
	EXPECT_EQ(mm.size(), 1u);
}

// ============================= Unordered_set ==========================================

TEST(UnorderedSet, DefaultConstructedIsEmpty) {
	Unordered_set<int> s;
	EXPECT_TRUE(s.empty());
	EXPECT_EQ(s.size(), 0u);
}

TEST(UnorderedSet, InsertRejectsDuplicates) {
	Unordered_set<int> s;
	auto [it1, ok1] = s.insert(5);
	EXPECT_TRUE(ok1);
	auto [it2, ok2] = s.insert(5);
	EXPECT_FALSE(ok2);
	EXPECT_EQ(s.size(), 1u);
}

TEST(UnorderedSet, ContainsAndFind) {
	Unordered_set<int> s{1, 2, 3};
	EXPECT_TRUE(s.contains(2));
	EXPECT_FALSE(s.contains(42));
	EXPECT_NE(s.find(2), s.end());
}

TEST(UnorderedSet, EraseRemovesElement) {
	Unordered_set<int> s{1, 2, 3};
	EXPECT_EQ(s.erase(2), 1u);
	EXPECT_FALSE(s.contains(2));
}

TEST(UnorderedSet, InitializerListDeduplicates) {
	Unordered_set<int> s{1, 1, 2, 2, 3};
	EXPECT_EQ(s.size(), 3u);
}

TEST(UnorderedSet, IterationCoversAllElementsExactlyOnce) {
	Unordered_set<int> s{1, 2, 3, 4, 5};
	std::vector<int> collected(s.begin(), s.end());
	std::sort(collected.begin(), collected.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 2, 3, 4, 5}));
}

// ============================= Unordered_multiset =====================================

TEST(UnorderedMultiset, AllowsDuplicates) {
	Unordered_multiset<int> ms{1, 1, 2, 3, 1};
	EXPECT_EQ(ms.size(), 5u);
	EXPECT_EQ(ms.count(1), 3u);
}

TEST(UnorderedMultiset, EraseByValueRemovesAllOccurrences) {
	Unordered_multiset<int> ms{1, 1, 2, 1};
	size_t removed = ms.erase(1);
	EXPECT_EQ(removed, 3u);
	EXPECT_EQ(ms.size(), 1u);
}

TEST(UnorderedMultiset, EqualRangeCoversAllDuplicates) {
	Unordered_multiset<int> ms{1, 2, 2, 2, 3};
	auto range = ms.equal_range(2);
	int count = 0;
	for (auto it = range.first; it != range.second; ++it)
		++count;
	EXPECT_EQ(count, 3);
}
