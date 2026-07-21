// Unit tests for My_algorithms/My_algorithms.h
// find()/sort() in Linear_search/Binary_search/*_sort are protected, so we use
// small accessor classes ("using Base::method;") to test the algorithm logic
// directly, without interactive console input/output.

// My_algorithms.h uses the MSVC-specific _NODISCARD macro (normally provided
// by <sal.h> on Visual Studio). It is not available on g++/Linux, so we define it ourselves before the include.
#ifndef _NODISCARD
#define _NODISCARD [[nodiscard]]
#endif

#include "My_algorithms.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

	// Note: Fields<T> is a virtual base for all *_search/*_sort mixins,
	// so "using Base::Base;" (inherited constructors) would not initialize it correctly.
	// We write explicit constructors that initialize both Fields<T> and the direct base.

	template <typename T>
	struct LinearSearchTestable : public Linear_search<T> {
		LinearSearchTestable(T* data, size_t s) : Fields<T>(data, s), Linear_search<T>(data, s) { }
		template <typename C>
		LinearSearchTestable(C& data) : Fields<T>(data), Linear_search<T>(data) { }
		using Linear_search<T>::find;
		using Linear_search<T>::find_async;
	};

	template <typename T>
	struct BinarySearchTestable : public Binary_search<T> {
		BinarySearchTestable(T* data, size_t s) : Fields<T>(data, s), Binary_search<T>(data, s) { }
		template <typename C>
		BinarySearchTestable(C& data) : Fields<T>(data), Binary_search<T>(data) { }
		using Binary_search<T>::find;
		using Binary_search<T>::find_async;
	};

	template <typename T>
	struct SelectionSortTestable : public Selection_sort<T> {
		SelectionSortTestable(T* data, size_t s) : Fields<T>(data, s), Selection_sort<T>(data, s) { }
		template <typename C>
		SelectionSortTestable(C& data) : Fields<T>(data), Selection_sort<T>(data) { }
		using Selection_sort<T>::sort;
	};

	template <typename T>
	struct BubbleSortTestable : public Bubble_sort<T> {
		BubbleSortTestable(T* data, size_t s) : Fields<T>(data, s), Bubble_sort<T>(data, s) { }
		template <typename C>
		BubbleSortTestable(C& data) : Fields<T>(data), Bubble_sort<T>(data) { }
		using Bubble_sort<T>::sort;
	};

	template <typename T>
	struct InsertionSortTestable : public Insertion_sort<T> {
		InsertionSortTestable(T* data, size_t s) : Fields<T>(data, s), Insertion_sort<T>(data, s) { }
		template <typename C>
		InsertionSortTestable(C& data) : Fields<T>(data), Insertion_sort<T>(data) { }
		using Insertion_sort<T>::sort;
	};

	template <typename T>
	struct QuickSortTestable : public Quick_sort<T> {
		QuickSortTestable(T* data, size_t s) : Fields<T>(data, s), Quick_sort<T>(data, s) { }
		template <typename C>
		QuickSortTestable(C& data) : Fields<T>(data), Quick_sort<T>(data) { }
		using Quick_sort<T>::sort;
	};

} // namespace

// ============================= Fields ========================================

TEST(Fields, ConstructsFromRawPointerAndSize) {
	int data[] = {3, 1, 2};
	Fields<int> f(data, 3);
	EXPECT_EQ(f.size(), 3u);
	EXPECT_EQ(f.get_elem(0), 3);
	EXPECT_EQ(f.get_elem(2), 2);
}

TEST(Fields, ConstructsFromContainerReference) {
	std::vector<int> v{5, 6, 7, 8};
	Fields<int> f(v);
	EXPECT_EQ(f.size(), 4u);
	EXPECT_EQ(f.get_elem(1), 6);
}

TEST(Fields, ConstructsFromMovedVector) {
	Fields<int> f(std::vector<int>{9, 10});
	EXPECT_EQ(f.size(), 2u);
}

TEST(Fields, PerformSyncCopiesBackToOriginalPointer) {
	int data[] = {1, 2, 3};
	Fields<int> f(data, 3);
	f.get_elem(0) = 100;
	f.perform_sync();
	EXPECT_EQ(data[0], 100);
}

TEST(Fields, PerformSyncAssignsBackToOriginalContainer) {
	std::vector<int> v{1, 2, 3};
	Fields<int> f(v);
	f.get_elem(0) = 42;
	f.perform_sync();
	EXPECT_EQ(v[0], 42);
}

TEST(Fields, BeginEndIterateOverAllElements) {
	std::vector<int> v{1, 2, 3, 4};
	Fields<int> f(v);
	int sum = 0;
	for (auto it = f.begin(); it != f.end(); ++it)
		sum += *it;
	EXPECT_EQ(sum, 10);
}

TEST(Fields, IsSortedReflectsActualOrder) {
	std::vector<int> sorted_v{1, 2, 3};
	Fields<int> f_sorted(sorted_v);
	EXPECT_TRUE(f_sorted.is_sorted(f_sorted.begin(), f_sorted.end()));

	std::vector<int> unsorted_v{3, 1, 2};
	Fields<int> f_unsorted(unsorted_v);
	EXPECT_FALSE(f_unsorted.is_sorted(f_unsorted.begin(), f_unsorted.end()));
}

// ============================= Linear_search =================================

TEST(LinearSearch, FindsAllOccurrencesOfKey) {
	std::vector<int> v{4, 2, 7, 2, 9, 2};
	LinearSearchTestable<int> s(v);
	auto result = s.find(2);
	ASSERT_EQ(result.size(), 3u);
	EXPECT_EQ(result[0], 1u);
	EXPECT_EQ(result[1], 3u);
	EXPECT_EQ(result[2], 5u);
}

TEST(LinearSearch, ReturnsEmptyWhenKeyNotFound) {
	std::vector<int> v{1, 2, 3};
	LinearSearchTestable<int> s(v);
	EXPECT_TRUE(s.find(100).empty());
}

TEST(LinearSearch, WorksOnUnsortedData) {
	std::vector<int> v{5, 1, 9, 1, 3};
	LinearSearchTestable<int> s(v);
	auto result = s.find(1);
	ASSERT_EQ(result.size(), 2u);
	EXPECT_EQ(result[0], 1u);
	EXPECT_EQ(result[1], 3u);
}

TEST(LinearSearch, AsyncFindMatchesSyncFind) {
	std::vector<int> v{1, 2, 3, 2, 1};
	LinearSearchTestable<int> s(v);
	auto future = s.find_async(2);
	auto result = future.get();
	ASSERT_EQ(result.size(), 2u);
	EXPECT_EQ(result[0], 1u);
	EXPECT_EQ(result[1], 3u);
}

TEST(LinearSearch, WorksWithStrings) {
	std::vector<std::string> v{"a", "bb", "ccc", "bb"};
	LinearSearchTestable<std::string> s(v);
	auto result = s.find("bb");
	ASSERT_EQ(result.size(), 2u);
	EXPECT_EQ(result[0], 1u);
	EXPECT_EQ(result[1], 3u);
}

// ============================= Binary_search =================================

TEST(BinarySearch, FindsRangeOfEqualElementsInSortedData) {
	std::vector<int> v{1, 2, 2, 2, 5, 8};
	BinarySearchTestable<int> s(v);
	auto result = s.find(2);
	ASSERT_EQ(result.size(), 3u);
	EXPECT_EQ(result[0], 1u);
	EXPECT_EQ(result[2], 3u);
}

TEST(BinarySearch, ReturnsEmptyWhenKeyNotFound) {
	std::vector<int> v{1, 3, 5, 7};
	BinarySearchTestable<int> s(v);
	EXPECT_TRUE(s.find(4).empty());
}

TEST(BinarySearch, ReturnsEmptyForEmptyContainer) {
	std::vector<int> v{};
	BinarySearchTestable<int> s(v);
	EXPECT_TRUE(s.find(1).empty());
}

TEST(BinarySearch, ThrowsWhenDataIsNotSorted) {
	std::vector<int> v{3, 1, 2};
	BinarySearchTestable<int> s(v);
	EXPECT_THROW(s.find(1), std::runtime_error);
}

TEST(BinarySearch, FindsSingleElement) {
	std::vector<int> v{1, 2, 3, 4, 5};
	BinarySearchTestable<int> s(v);
	auto result = s.find(4);
	ASSERT_EQ(result.size(), 1u);
	EXPECT_EQ(result[0], 3u);
}

TEST(BinarySearch, AsyncFindMatchesSyncFind) {
	std::vector<int> v{1, 2, 3, 4, 5};
	BinarySearchTestable<int> s(v);
	auto future = s.find_async(5);
	auto result = future.get();
	ASSERT_EQ(result.size(), 1u);
	EXPECT_EQ(result[0], 4u);
}

// ============================= Sorting algorithms =============================

class SortAlgorithmTest : public ::testing::TestWithParam<std::string> { };

TEST(SelectionSort, SortsUnorderedVector) {
	std::vector<int> v{5, 3, 8, 1, 9, 2};
	SelectionSortTestable<int> s(v);
	s.sort();
	std::vector<int> expected{1, 2, 3, 5, 8, 9};
	EXPECT_TRUE(std::equal(s.begin(), s.end(), expected.begin()));
}

TEST(SelectionSort, HandlesEmptyAndSingleElement) {
	std::vector<int> empty_v{};
	SelectionSortTestable<int> s_empty(empty_v);
	EXPECT_NO_THROW(s_empty.sort());

	std::vector<int> one_v{42};
	SelectionSortTestable<int> s_one(one_v);
	s_one.sort();
	EXPECT_EQ(*s_one.begin(), 42);
}

TEST(SelectionSort, HandlesDuplicatesAndAlreadySorted) {
	std::vector<int> v{1, 1, 2, 2, 3};
	SelectionSortTestable<int> s(v);
	s.sort();
	std::vector<int> expected{1, 1, 2, 2, 3};
	EXPECT_TRUE(std::equal(s.begin(), s.end(), expected.begin()));
}

TEST(BubbleSort, SortsUnorderedVector) {
	std::vector<int> v{9, 4, 1, 7, 3};
	BubbleSortTestable<int> s(v);
	s.sort();
	std::vector<int> expected{1, 3, 4, 7, 9};
	EXPECT_TRUE(std::equal(s.begin(), s.end(), expected.begin()));
}

TEST(BubbleSort, HandlesEmptyAndSingleElement) {
	std::vector<int> empty_v{};
	BubbleSortTestable<int> s_empty(empty_v);
	EXPECT_NO_THROW(s_empty.sort());

	std::vector<int> one_v{7};
	BubbleSortTestable<int> s_one(one_v);
	s_one.sort();
	EXPECT_EQ(*s_one.begin(), 7);
}

TEST(BubbleSort, HandlesReverseSortedInput) {
	std::vector<int> v{5, 4, 3, 2, 1};
	BubbleSortTestable<int> s(v);
	s.sort();
	std::vector<int> expected{1, 2, 3, 4, 5};
	EXPECT_TRUE(std::equal(s.begin(), s.end(), expected.begin()));
}

TEST(InsertionSort, SortsUnorderedVector) {
	std::vector<int> v{6, 2, 9, 0, 4};
	InsertionSortTestable<int> s(v);
	s.sort();
	std::vector<int> expected{0, 2, 4, 6, 9};
	EXPECT_TRUE(std::equal(s.begin(), s.end(), expected.begin()));
}

TEST(InsertionSort, HandlesEmptyAndSingleElement) {
	std::vector<int> empty_v{};
	InsertionSortTestable<int> s_empty(empty_v);
	EXPECT_NO_THROW(s_empty.sort());

	std::vector<int> one_v{3};
	InsertionSortTestable<int> s_one(one_v);
	s_one.sort();
	EXPECT_EQ(*s_one.begin(), 3);
}

TEST(InsertionSort, StableOnAlreadySortedInput) {
	std::vector<int> v{1, 2, 3, 4, 5};
	InsertionSortTestable<int> s(v);
	s.sort();
	std::vector<int> expected{1, 2, 3, 4, 5};
	EXPECT_TRUE(std::equal(s.begin(), s.end(), expected.begin()));
}

TEST(QuickSort, SortsUnorderedVector) {
	std::vector<int> v{8, 3, 5, 1, 9, 2, 7};
	QuickSortTestable<int> s(v);
	s.sort();
	std::vector<int> expected{1, 2, 3, 5, 7, 8, 9};
	EXPECT_TRUE(std::equal(s.begin(), s.end(), expected.begin()));
}

TEST(QuickSort, HandlesEmptyAndSingleElement) {
	std::vector<int> empty_v{};
	QuickSortTestable<int> s_empty(empty_v);
	EXPECT_NO_THROW(s_empty.sort());

	std::vector<int> one_v{15};
	QuickSortTestable<int> s_one(one_v);
	s_one.sort();
	EXPECT_EQ(*s_one.begin(), 15);
}

TEST(QuickSort, HandlesManyDuplicates) {
	std::vector<int> v{4, 4, 4, 2, 2, 5, 4};
	QuickSortTestable<int> s(v);
	s.sort();
	std::vector<int> expected{2, 2, 4, 4, 4, 4, 5};
	EXPECT_TRUE(std::equal(s.begin(), s.end(), expected.begin()));
}

// ============================= Sort<T> facade + async ==========================

TEST(SortFacade, QuickSortAsyncSyncsBackToOriginalContainer) {
	std::vector<int> v{5, 3, 1, 4, 2};
	Sort<int> sorter(v);
	auto future = sorter.qsort_async();
	future.get();
	std::vector<int> expected{1, 2, 3, 4, 5};
	// qsort_async internally calls perform_sync(), which writes the result back into v.
	EXPECT_EQ(v, expected);
}

TEST(SortFacade, SelectionSortAsyncSyncsBackToOriginalArray) {
	int data[] = {9, 1, 8, 2, 7};
	Sort<int> sorter(data, 5);
	auto future = sorter.ssort_async();
	future.get();
	int expected[] = {1, 2, 7, 8, 9};
	for (int i = 0; i < 5; ++i)
		EXPECT_EQ(data[i], expected[i]);
}

TEST(SortFacade, BubbleSortAsyncProducesSortedResult) {
	std::vector<int> v{3, 3, 1, 2};
	Sort<int> sorter(v);
	sorter.bsort_async().get();
	std::vector<int> expected{1, 2, 3, 3};
	EXPECT_EQ(v, expected);
}

TEST(SortFacade, InsertionSortAsyncProducesSortedResult) {
	std::vector<int> v{10, -1, 5, 0};
	Sort<int> sorter(v);
	sorter.isort_async().get();
	std::vector<int> expected{-1, 0, 5, 10};
	EXPECT_EQ(v, expected);
}

// ============================= Search<T> facade =================================

TEST(SearchFacade, ConstructsFromContainerWithoutThrowing) {
	std::vector<int> v{1, 2, 3};
	EXPECT_NO_THROW((Search<int>(v)));
}
