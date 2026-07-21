// Unit tests for sequence containers in ADT/ADT.h:
// Forward_list, List, Deque, Vector, Vector<bool>, Stack, Queue.

#include "ADT.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ============================= Forward_list ===================================

TEST(ForwardList, DefaultConstructedIsEmpty) {
	Forward_list<int> l;
	EXPECT_TRUE(l.empty());
	EXPECT_EQ(l.size(), 0u);
}

TEST(ForwardList, PushFrontAddsElementsInReverseOrder) {
	Forward_list<int> l;
	l.push_front(3);
	l.push_front(2);
	l.push_front(1);
	ASSERT_EQ(l.size(), 3u);
	auto it = l.begin();
	EXPECT_EQ(*it, 1);
	++it;
	EXPECT_EQ(*it, 2);
	++it;
	EXPECT_EQ(*it, 3);
}

TEST(ForwardList, PushBackAddsElementsInOrder) {
	Forward_list<int> l;
	l.push_back(1);
	l.push_back(2);
	l.push_back(3);
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 2, 3}));
}

TEST(ForwardList, PopFrontAndPopBackRemoveElements) {
	Forward_list<int> l{1, 2, 3};
	l.pop_front();
	EXPECT_EQ(l.front(), 2);
	l.pop_back();
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{2}));
}

TEST(ForwardList, FrontThrowsOnEmptyList) {
	Forward_list<int> l;
	EXPECT_THROW(l.front(), std::runtime_error);
}

TEST(ForwardList, FindReturnsTrueOnlyIfPresent) {
	Forward_list<int> l{1, 2, 3};
	EXPECT_TRUE(l.find(2));
	EXPECT_FALSE(l.find(42));
}

TEST(ForwardList, RemoveDeletesAllMatchingElements) {
	Forward_list<int> l{1, 2, 1, 3, 1};
	l.remove(1);
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{2, 3}));
	EXPECT_EQ(l.size(), 2u);
}

TEST(ForwardList, ClearEmptiesTheList) {
	Forward_list<int> l{1, 2, 3};
	l.clear();
	EXPECT_TRUE(l.empty());
	EXPECT_EQ(l.size(), 0u);
}

TEST(ForwardList, InsertAfterAddsElementInMiddle) {
	Forward_list<int> l{1, 3};
	auto it = l.begin();
	l.insert_after(it, 2);
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 2, 3}));
}

TEST(ForwardList, InsertAfterBeforeBeginActsLikePushFront) {
	Forward_list<int> l{2, 3};
	l.insert_after(l.before_begin(), 1);
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 2, 3}));
}

TEST(ForwardList, EraseAfterRemovesFollowingElement) {
	Forward_list<int> l{1, 2, 3};
	l.erase_after(l.begin());
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 3}));
}

TEST(ForwardList, CopyConstructorMakesIndependentCopy) {
	Forward_list<int> a{1, 2, 3};
	Forward_list<int> b(a);
	b.push_back(4);
	EXPECT_EQ(a.size(), 3u);
	EXPECT_EQ(b.size(), 4u);
}

TEST(ForwardList, MoveConstructorTransfersOwnership) {
	Forward_list<int> a{1, 2, 3};
	Forward_list<int> b(std::move(a));
	EXPECT_TRUE(a.empty());
	EXPECT_EQ(b.size(), 3u);
}

TEST(ForwardList, SwapExchangesContents) {
	Forward_list<int> a{1, 2};
	Forward_list<int> b{9};
	a.swap(b);
	std::vector<int> collected_a(a.begin(), a.end());
	std::vector<int> collected_b(b.begin(), b.end());
	EXPECT_EQ(collected_a, (std::vector<int>{9}));
	EXPECT_EQ(collected_b, (std::vector<int>{1, 2}));
}

TEST(ForwardList, EmplaceFrontAndEmplaceBackConstructInPlace) {
	Forward_list<std::string> l;
	l.emplace_back("b");
	l.emplace_front("a");
	std::vector<std::string> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<std::string>{"a", "b"}));
}

// ============================= List (bidirectional) ============================

TEST(List, DefaultConstructedIsEmpty) {
	List<int> l;
	EXPECT_TRUE(l.empty());
	EXPECT_EQ(l.size(), 0u);
}

TEST(List, PushBackAndPushFront) {
	List<int> l;
	l.push_back(2);
	l.push_back(3);
	l.push_front(1);
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 2, 3}));
}

TEST(List, FrontAndBackReturnEndpoints) {
	List<int> l{10, 20, 30};
	EXPECT_EQ(l.front(), 10);
	EXPECT_EQ(l.back(), 30);
}

TEST(List, PopFrontAndPopBack) {
	List<int> l{1, 2, 3, 4};
	l.pop_front();
	l.pop_back();
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{2, 3}));
}

TEST(List, InsertAtIteratorPosition) {
	List<int> l{1, 3};
	auto it = l.begin();
	++it;
	l.insert(it, 2);
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 2, 3}));
}

TEST(List, EraseRemovesElementAtIterator) {
	List<int> l{1, 2, 3};
	auto it = l.begin();
	++it;
	l.erase(it);
	std::vector<int> collected(l.begin(), l.end());
	EXPECT_EQ(collected, (std::vector<int>{1, 3}));
}

TEST(List, ReverseIteratorsTraverseBackwards) {
	List<int> l{1, 2, 3};
	std::vector<int> collected(l.rbegin(), l.rend());
	EXPECT_EQ(collected, (std::vector<int>{3, 2, 1}));
}

TEST(List, CopyConstructorIsIndependent) {
	List<int> a{1, 2, 3};
	List<int> b(a);
	b.push_back(4);
	EXPECT_EQ(a.size(), 3u);
	EXPECT_EQ(b.size(), 4u);
}

TEST(List, MoveConstructorTransfersOwnership) {
	List<int> a{1, 2, 3};
	List<int> b(std::move(a));
	EXPECT_TRUE(a.empty());
	EXPECT_EQ(b.size(), 3u);
}

TEST(List, ClearEmptiesTheList) {
	List<int> l{1, 2, 3};
	l.clear();
	EXPECT_TRUE(l.empty());
}

TEST(List, EmplaceBackConstructsInPlace) {
	List<std::string> l;
	l.emplace_back("hello");
	EXPECT_EQ(l.back(), "hello");
}

// ============================= Deque =============================================

TEST(Deque, DefaultConstructedIsEmpty) {
	Deque<int> d;
	EXPECT_TRUE(d.empty());
	EXPECT_EQ(d.size(), 0u);
}

TEST(Deque, PushBackAndPushFrontMaintainOrder) {
	Deque<int> d;
	d.push_back(2);
	d.push_back(3);
	d.push_front(1);
	EXPECT_EQ(d.size(), 3u);
	EXPECT_EQ(d[0], 1);
	EXPECT_EQ(d[1], 2);
	EXPECT_EQ(d[2], 3);
}

TEST(Deque, PopBackAndPopFront) {
	Deque<int> d;
	for (int i = 0; i < 5; ++i)
		d.push_back(i);
	d.pop_front();
	d.pop_back();
	EXPECT_EQ(d.size(), 3u);
	EXPECT_EQ(d.front(), 1);
	EXPECT_EQ(d.back(), 3);
}

TEST(Deque, OperatorIndexAndAtMatch) {
	Deque<int> d;
	for (int i = 0; i < 10; ++i)
		d.push_back(i * i);
	for (int i = 0; i < 10; ++i)
		EXPECT_EQ(d[i], d.at(i));
	EXPECT_EQ(d.at(9), 81);
}

TEST(Deque, AtThrowsOnOutOfRange) {
	Deque<int> d{1, 2, 3};
	EXPECT_THROW(d.at(100), std::out_of_range);
}

TEST(Deque, HandlesManyPushesAcrossBlockBoundaries) {
	Deque<int> d;
	for (int i = 0; i < 1000; ++i)
		d.push_back(i);
	ASSERT_EQ(d.size(), 1000u);
	for (int i = 0; i < 1000; ++i)
		EXPECT_EQ(d[i], i);
}

TEST(Deque, PushFrontManyMaintainsCorrectOrder) {
	Deque<int> d;
	for (int i = 0; i < 500; ++i)
		d.push_front(i);
	ASSERT_EQ(d.size(), 500u);
	for (int i = 0; i < 500; ++i)
		EXPECT_EQ(d[i], 499 - i);
}

TEST(Deque, IteratorsTraverseInOrder) {
	Deque<int> d{5, 6, 7, 8};
	std::vector<int> collected(d.begin(), d.end());
	EXPECT_EQ(collected, (std::vector<int>{5, 6, 7, 8}));
}

TEST(Deque, ClearEmptiesDeque) {
	Deque<int> d{1, 2, 3};
	d.clear();
	EXPECT_TRUE(d.empty());
	EXPECT_EQ(d.size(), 0u);
}

TEST(Deque, CopyConstructorIsIndependent) {
	Deque<int> a{1, 2, 3};
	Deque<int> b(a);
	b.push_back(4);
	EXPECT_EQ(a.size(), 3u);
	EXPECT_EQ(b.size(), 4u);
}

// ============================= Vector ============================================

TEST(Vector, DefaultConstructedIsEmpty) {
	Vector<int> v;
	EXPECT_TRUE(v.empty());
	EXPECT_EQ(v.size(), 0u);
}

TEST(Vector, PushBackGrowsSizeAndKeepsOrder) {
	Vector<int> v;
	for (int i = 0; i < 20; ++i)
		v.push_back(i);
	ASSERT_EQ(v.size(), 20u);
	for (int i = 0; i < 20; ++i)
		EXPECT_EQ(v[i], i);
}

TEST(Vector, PopBackShrinksSize) {
	Vector<int> v{1, 2, 3};
	v.pop_back();
	EXPECT_EQ(v.size(), 2u);
	EXPECT_EQ(v.back(), 2);
}

TEST(Vector, ReserveIncreasesCapacityNotSize) {
	Vector<int> v;
	v.reserve(100);
	EXPECT_GE(v.capacity(), 100u);
	EXPECT_EQ(v.size(), 0u);
}

TEST(Vector, ResizeGrowsWithDefaultValuesAndShrinks) {
	Vector<int> v{1, 2, 3};
	v.resize(5);
	EXPECT_EQ(v.size(), 5u);
	v.resize(1);
	EXPECT_EQ(v.size(), 1u);
	EXPECT_EQ(v.front(), 1);
}

TEST(Vector, ResizeWithValueFillsNewElements) {
	Vector<int> v{1, 2};
	v.resize(5, 9);
	ASSERT_EQ(v.size(), 5u);
	EXPECT_EQ(v[2], 9);
	EXPECT_EQ(v[4], 9);
}

TEST(Vector, ShrinkToFitReducesCapacityToSize) {
	Vector<int> v;
	v.reserve(100);
	v.push_back(1);
	v.push_back(2);
	v.shrink_to_fit();
	EXPECT_EQ(v.capacity(), v.size());
}

TEST(Vector, ClearRemovesAllElementsButKeepsCapacity) {
	Vector<int> v{1, 2, 3};
	size_t cap_before = v.capacity();
	v.clear();
	EXPECT_EQ(v.size(), 0u);
	EXPECT_EQ(v.capacity(), cap_before);
}

TEST(Vector, InitializerListConstructor) {
	Vector<int> v{10, 20, 30};
	ASSERT_EQ(v.size(), 3u);
	EXPECT_EQ(v[1], 20);
}

TEST(Vector, CopyConstructorIsIndependent) {
	Vector<int> a{1, 2, 3};
	Vector<int> b(a);
	b.push_back(4);
	EXPECT_EQ(a.size(), 3u);
	EXPECT_EQ(b.size(), 4u);
}

TEST(Vector, MoveConstructorTransfersBuffer) {
	Vector<int> a{1, 2, 3};
	int* original_data_ptr = &a[0];
	Vector<int> b(std::move(a));
	EXPECT_EQ(&b[0], original_data_ptr);
	EXPECT_EQ(a.size(), 0u);
}

TEST(Vector, IteratorsSupportRandomAccess) {
	Vector<int> v{1, 2, 3, 4, 5};
	auto it = v.begin();
	EXPECT_EQ(*(it + 2), 3);
	EXPECT_EQ(v.end() - v.begin(), 5);
	std::sort(v.begin(), v.end(), std::greater<int>());
	EXPECT_EQ(v[0], 5);
}

TEST(Vector, RangeConstructorFromIterators) {
	std::vector<int> src{7, 8, 9};
	Vector<int> v(src.begin(), src.end());
	ASSERT_EQ(v.size(), 3u);
	EXPECT_EQ(v[0], 7);
	EXPECT_EQ(v[2], 9);
}

// ---- Vector<bool> specialization ----

TEST(VectorBool, PushBackAndIndexing) {
	Vector<bool> v;
	v.push_back(true);
	v.push_back(false);
	v.push_back(true);
	ASSERT_EQ(v.size(), 3u);
	EXPECT_TRUE(v[0]);
	EXPECT_FALSE(v[1]);
	EXPECT_TRUE(v[2]);
}

TEST(VectorBool, FlipInvertsAllBits) {
	Vector<bool> v;
	v.push_back(true);
	v.push_back(false);
	v.flip();
	EXPECT_FALSE(v[0]);
	EXPECT_TRUE(v[1]);
}

// ============================= Stack (adapter) ====================================

TEST(Stack, PushPopFollowLIFOOrder) {
	Stack<int> s;
	s.push(1);
	s.push(2);
	s.push(3);
	EXPECT_EQ(s.top(), 3);
	s.pop();
	EXPECT_EQ(s.top(), 2);
	EXPECT_EQ(s.size(), 2u);
}

TEST(Stack, EmptyReflectsState) {
	Stack<int> s;
	EXPECT_TRUE(s.empty());
	s.push(1);
	EXPECT_FALSE(s.empty());
}

TEST(Stack, EmplaceConstructsInPlace) {
	Stack<std::string> s;
	s.emplace("hi");
	EXPECT_EQ(s.top(), "hi");
}

TEST(Stack, EqualityComparesUnderlyingContainers) {
	Stack<int> a;
	Stack<int> b;
	a.push(1);
	b.push(1);
	EXPECT_TRUE(a == b);
	a.push(2);
	EXPECT_TRUE(a != b);
}

// ============================= Queue (adapter) ====================================

TEST(Queue, PushPopFollowFIFOOrder) {
	Queue<int> q;
	q.push(1);
	q.push(2);
	q.push(3);
	EXPECT_EQ(q.front(), 1);
	EXPECT_EQ(q.back(), 3);
	q.pop();
	EXPECT_EQ(q.front(), 2);
	EXPECT_EQ(q.size(), 2u);
}

TEST(Queue, EmptyReflectsState) {
	Queue<int> q;
	EXPECT_TRUE(q.empty());
	q.push(42);
	EXPECT_FALSE(q.empty());
}

TEST(Queue, EmplaceConstructsInPlace) {
	Queue<std::string> q;
	q.emplace("world");
	EXPECT_EQ(q.front(), "world");
}
