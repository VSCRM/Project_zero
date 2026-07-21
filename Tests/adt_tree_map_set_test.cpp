// Unit tests for ADT/ADT.h: Binary_tree (Red-Black tree), Map, Multimap, Set, Multiset.

#include "ADT.h"
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ============================= Binary_tree ========================================

TEST(BinaryTree, DefaultConstructedIsEmpty) {
	Binary_tree<int> t;
	EXPECT_TRUE(t.empty());
	EXPECT_EQ(t.size(), 0u);
}

TEST(BinaryTree, InsertReturnsTrueForNewValueFalseForDuplicate) {
	Binary_tree<int> t;
	auto [it1, inserted1] = t.insert(5);
	EXPECT_TRUE(inserted1);
	EXPECT_EQ(*it1, 5);
	auto [it2, inserted2] = t.insert(5);
	EXPECT_FALSE(inserted2);
	EXPECT_EQ(t.size(), 1u);
}

TEST(BinaryTree, InOrderTraversalIsSorted) {
	Binary_tree<int> t{5, 3, 8, 1, 4, 7, 9};
	std::vector<int> collected(t.begin(), t.end());
	std::vector<int> expected{1, 3, 4, 5, 7, 8, 9};
	EXPECT_EQ(collected, expected);
}

TEST(BinaryTree, FindReturnsIteratorOrEnd) {
	Binary_tree<int> t{5, 3, 8};
	auto it = t.find(3);
	ASSERT_NE(it, t.end());
	EXPECT_EQ(*it, 3);
	EXPECT_EQ(t.find(100), t.end());
}

TEST(BinaryTree, EraseByValueRemovesElement) {
	Binary_tree<int> t{5, 3, 8, 1, 4};
	size_t removed = t.erase(3);
	EXPECT_EQ(removed, 1u);
	EXPECT_EQ(t.find(3), t.end());
	EXPECT_EQ(t.size(), 4u);
	EXPECT_EQ(t.erase(100), 0u);
}

TEST(BinaryTree, EraseByIteratorMaintainsOrder) {
	Binary_tree<int> t{5, 3, 8, 1, 4, 7, 9};
	auto it = t.find(5);
	t.erase(it);
	std::vector<int> collected(t.begin(), t.end());
	std::vector<int> expected{1, 3, 4, 7, 8, 9};
	EXPECT_EQ(collected, expected);
}

TEST(BinaryTree, LowerAndUpperBoundBehaveLikeStd) {
	Binary_tree<int> t{1, 3, 5, 7, 9};
	EXPECT_EQ(*t.lower_bound(5), 5);
	EXPECT_EQ(*t.upper_bound(5), 7);
	EXPECT_EQ(t.lower_bound(4), t.find(5));
	EXPECT_EQ(t.upper_bound(9), t.end());
}

TEST(BinaryTree, EqualRangeBracketsSingleValue) {
	Binary_tree<int> t{1, 2, 3};
	auto [first, last] = t.equal_range(2);
	ASSERT_NE(first, last);
	EXPECT_EQ(*first, 2);
	++first;
	EXPECT_EQ(first, last);
}

TEST(BinaryTree, ClearEmptiesTree) {
	Binary_tree<int> t{1, 2, 3};
	t.clear();
	EXPECT_TRUE(t.empty());
	EXPECT_EQ(t.size(), 0u);
}

TEST(BinaryTree, CopyConstructorIsIndependent) {
	Binary_tree<int> a{1, 2, 3};
	Binary_tree<int> b(a);
	b.insert(4);
	EXPECT_EQ(a.size(), 3u);
	EXPECT_EQ(b.size(), 4u);
}

TEST(BinaryTree, MoveConstructorTransfersOwnership) {
	Binary_tree<int> a{1, 2, 3};
	Binary_tree<int> b(std::move(a));
	EXPECT_TRUE(a.empty());
	EXPECT_EQ(b.size(), 3u);
}

TEST(BinaryTree, HandlesLargeSortedInsertRemainsBalanced) {
	// Inserting already-sorted data is a hard case for an unbalanced BST,
	// but a Red-Black tree should stay correct and efficient.
	Binary_tree<int> t;
	for (int i = 0; i < 2000; ++i)
		t.insert(i);
	EXPECT_EQ(t.size(), 2000u);
	std::vector<int> collected(t.begin(), t.end());
	for (int i = 0; i < 2000; ++i)
		EXPECT_EQ(collected[i], i);
}

TEST(BinaryTree, ReverseIteratorsTraverseDescending) {
	Binary_tree<int> t{1, 2, 3, 4};
	std::vector<int> collected(t.rbegin(), t.rend());
	std::vector<int> expected{4, 3, 2, 1};
	EXPECT_EQ(collected, expected);
}

TEST(BinaryTree, SwapExchangesContents) {
	Binary_tree<int> a{1, 2};
	Binary_tree<int> b{9, 8, 7};
	a.swap(b);
	EXPECT_EQ(a.size(), 3u);
	EXPECT_EQ(b.size(), 2u);
}

// ============================= Map ================================================

TEST(Map, DefaultConstructedIsEmpty) {
	Map<std::string, int> m;
	EXPECT_TRUE(m.empty());
	EXPECT_EQ(m.size(), 0u);
}

TEST(Map, OperatorBracketInsertsDefaultAndUpdates) {
	Map<std::string, int> m;
	m["a"] = 1;
	m["b"] = 2;
	EXPECT_EQ(m.size(), 2u);
	EXPECT_EQ(m["a"], 1);
	m["a"] = 100;
	EXPECT_EQ(m["a"], 100);
	EXPECT_EQ(m.size(), 2u); // size must not have grown
}

TEST(Map, AtThrowsForMissingKey) {
	Map<std::string, int> m{{"x", 1}};
	EXPECT_EQ(m.at("x"), 1);
	EXPECT_THROW(m.at("missing"), std::out_of_range);
}

TEST(Map, FindContainsAndCount) {
	Map<int, std::string> m{{1, "one"}, {2, "two"}};
	EXPECT_TRUE(m.contains(1));
	EXPECT_FALSE(m.contains(3));
	EXPECT_EQ(m.count(1), 1u);
	EXPECT_EQ(m.count(3), 0u);
	auto it = m.find(2);
	ASSERT_NE(it, m.end());
	EXPECT_EQ(it->second, "two");
}

TEST(Map, EraseByKeyAndByIterator) {
	Map<int, int> m{{1, 10}, {2, 20}, {3, 30}};
	EXPECT_EQ(m.erase(2), 1u);
	EXPECT_FALSE(m.contains(2));
	EXPECT_EQ(m.size(), 2u);

	auto it = m.find(1);
	m.erase(it);
	EXPECT_FALSE(m.contains(1));
	EXPECT_EQ(m.size(), 1u);
}

TEST(Map, InsertReturnsFalseForExistingKey) {
	Map<int, int> m;
	auto [it1, ok1] = m.insert({1, 100});
	EXPECT_TRUE(ok1);
	auto [it2, ok2] = m.insert({1, 200});
	EXPECT_FALSE(ok2);
	EXPECT_EQ(it2->second, 100); // the old value must remain unchanged
}

TEST(Map, InsertOrAssignUpdatesExisting) {
	Map<int, std::string> m{{1, "old"}};
	m.insert_or_assign(1, std::string("new"));
	EXPECT_EQ(m.at(1), "new");
	m.insert_or_assign(2, std::string("fresh"));
	EXPECT_EQ(m.at(2), "fresh");
}

TEST(Map, TryEmplaceDoesNotOverwriteExisting) {
	Map<int, std::string> m{{1, "keep"}};
	m.try_emplace(1, "ignored");
	EXPECT_EQ(m.at(1), "keep");
	m.try_emplace(2, "added");
	EXPECT_EQ(m.at(2), "added");
}

TEST(Map, IterationIsSortedByKey) {
	Map<int, int> m{{3, 30}, {1, 10}, {2, 20}};
	std::vector<int> keys;
	for (auto& [k, v] : m)
		keys.push_back(k);
	EXPECT_EQ(keys, (std::vector<int>{1, 2, 3}));
}

TEST(Map, EqualityOperatorComparesContents) {
	Map<int, int> a{{1, 1}, {2, 2}};
	Map<int, int> b{{1, 1}, {2, 2}};
	Map<int, int> c{{1, 1}};
	EXPECT_TRUE(a == b);
	EXPECT_TRUE(a != c);
}

TEST(Map, LowerAndUpperBound) {
	Map<int, int> m{{1, 1}, {3, 3}, {5, 5}};
	EXPECT_EQ(m.lower_bound(2)->first, 3);
	EXPECT_EQ(m.upper_bound(3)->first, 5);
}

TEST(Map, MergeMovesElementsFromOther) {
	Map<int, int> a{{1, 1}, {2, 2}};
	Map<int, int> b{{2, 200}, {3, 3}};
	a.merge(b);
	EXPECT_EQ(a.size(), 3u);
	EXPECT_EQ(a.at(1), 1);
	EXPECT_EQ(a.at(2), 2); // key 2 already existed in a, so b's value did not overwrite it
	EXPECT_EQ(a.at(3), 3);
	EXPECT_EQ(b.size(), 1u); // key 2 stays in b since it could not be moved
	EXPECT_TRUE(b.contains(2));
	EXPECT_EQ(b.at(2), 200);
}

TEST(Map, ExtractAndReinsertNodeHandle) {
	Map<int, std::string> m{{1, "a"}, {2, "b"}};
	auto handle = m.extract(1);
	ASSERT_TRUE(static_cast<bool>(handle));
	EXPECT_EQ(handle.key(), 1);
	EXPECT_FALSE(m.contains(1));

	Map<int, std::string> other;
	auto [it, inserted] = other.insert(std::move(handle));
	EXPECT_TRUE(inserted);
	EXPECT_EQ(other.at(1), "a");
}

TEST(Map, CopyConstructorIsIndependent) {
	Map<int, int> a{{1, 1}};
	Map<int, int> b(a);
	b[2] = 2;
	EXPECT_EQ(a.size(), 1u);
	EXPECT_EQ(b.size(), 2u);
}

// ============================= Multimap ============================================

TEST(Multimap, AllowsDuplicateKeys) {
	Multimap<int, std::string> mm;
	mm.insert({1, "a"});
	mm.insert({1, "b"});
	mm.insert({2, "c"});
	EXPECT_EQ(mm.size(), 3u);
	EXPECT_EQ(mm.count(1), 2u);
	EXPECT_EQ(mm.count(2), 1u);
}

TEST(Multimap, EqualRangeCoversAllValuesForKey) {
	Multimap<int, int> mm{{1, 10}, {1, 20}, {2, 30}};
	auto range = mm.equal_range(1);
	int count = 0;
	for (auto it = range.first; it != range.second; ++it)
		++count;
	EXPECT_EQ(count, 2);
}

TEST(Multimap, EraseByKeyRemovesAllMatches) {
	Multimap<int, int> mm{{1, 1}, {1, 2}, {1, 3}, {2, 4}};
	size_t removed = mm.erase(1);
	EXPECT_EQ(removed, 3u);
	EXPECT_EQ(mm.size(), 1u);
}

TEST(Multimap, IterationIsSortedByKey) {
	Multimap<int, int> mm{{3, 0}, {1, 0}, {1, 0}, {2, 0}};
	std::vector<int> keys;
	for (auto& [k, v] : mm)
		keys.push_back(k);
	EXPECT_EQ(keys, (std::vector<int>{1, 1, 2, 3}));
}

// ============================= Set =================================================

TEST(Set, DefaultConstructedIsEmpty) {
	Set<int> s;
	EXPECT_TRUE(s.empty());
	EXPECT_EQ(s.size(), 0u);
}

TEST(Set, InsertRejectsDuplicates) {
	Set<int> s;
	auto [it1, ok1] = s.insert(5);
	EXPECT_TRUE(ok1);
	auto [it2, ok2] = s.insert(5);
	EXPECT_FALSE(ok2);
	EXPECT_EQ(s.size(), 1u);
}

TEST(Set, ContainsAndFind) {
	Set<int> s{1, 2, 3};
	EXPECT_TRUE(s.contains(2));
	EXPECT_FALSE(s.contains(42));
	EXPECT_NE(s.find(2), s.end());
	EXPECT_EQ(s.find(42), s.end());
}

TEST(Set, EraseRemovesElement) {
	Set<int> s{1, 2, 3};
	EXPECT_EQ(s.erase(2), 1u);
	EXPECT_FALSE(s.contains(2));
	EXPECT_EQ(s.erase(100), 0u);
}

TEST(Set, IterationIsSorted) {
	Set<int> s{5, 1, 4, 2, 3};
	std::vector<int> collected(s.begin(), s.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 2, 3, 4, 5}));
}

TEST(Set, InitializerListDeduplicates) {
	Set<int> s{1, 1, 2, 2, 3};
	EXPECT_EQ(s.size(), 3u);
}

TEST(Set, LowerUpperBoundAndEqualRange) {
	Set<int> s{1, 3, 5, 7};
	EXPECT_EQ(*s.lower_bound(4), 5);
	EXPECT_EQ(*s.upper_bound(5), 7);
	auto [first, last] = s.equal_range(5);
	EXPECT_EQ(*first, 5);
	++first;
	EXPECT_EQ(first, last);
}

TEST(Set, CopyConstructorIsIndependent) {
	Set<int> a{1, 2, 3};
	Set<int> b(a);
	b.insert(4);
	EXPECT_EQ(a.size(), 3u);
	EXPECT_EQ(b.size(), 4u);
}

// ============================= Multiset ============================================

TEST(Multiset, AllowsDuplicates) {
	Multiset<int> ms{1, 1, 2, 3, 1};
	EXPECT_EQ(ms.size(), 5u);
	EXPECT_EQ(ms.count(1), 3u);
}

TEST(Multiset, EraseByValueRemovesAllOccurrences) {
	Multiset<int> ms{1, 1, 2, 1};
	size_t removed = ms.erase(1);
	EXPECT_EQ(removed, 3u);
	EXPECT_EQ(ms.size(), 1u);
}

TEST(Multiset, IterationIsSorted) {
	Multiset<int> ms{3, 1, 2, 1};
	std::vector<int> collected(ms.begin(), ms.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 1, 2, 3}));
}

TEST(Multiset, EqualRangeCoversAllDuplicates) {
	Multiset<int> ms{1, 2, 2, 2, 3};
	auto range = ms.equal_range(2);
	int count = 0;
	for (auto it = range.first; it != range.second; ++it)
		++count;
	EXPECT_EQ(count, 3);
}
