// Unit tests for Allocator/Allocator.h
// Covers: Pool_resource/Pool_allocator, Monotonic_resource/Monotonic_allocator,
// Stack_resource/Stack_allocator, Segregated_allocator, Debug_allocator.

#include "Allocator.h"
#include <cstdarg>
#include <gtest/gtest.h>
#include <list>
#include <map>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// ===================== Pool_resource / Pool_allocator =====================

TEST(PoolResource, AllocateReturnsNonNullAndUsable) {
	Pool_resource res(4);
	void* p = res.allocate(sizeof(int));
	ASSERT_NE(p, nullptr);
	*static_cast<int*>(p) = 42;
	EXPECT_EQ(*static_cast<int*>(p), 42);
	res.deallocate(p, sizeof(int));
}

TEST(PoolResource, ReusesFreedBlockOfSameSize) {
	Pool_resource res(4);
	void* first = res.allocate(sizeof(int));
	res.deallocate(first, sizeof(int));
	void* second = res.allocate(sizeof(int));
	// The pool reuses blocks from its free list, so the just-freed address should be reused.
	EXPECT_EQ(first, second);
	res.deallocate(second, sizeof(int));
}

TEST(PoolResource, GrowsChunksWhenExhausted) {
	Pool_resource res(2); // small chunk size, to easily trigger growth
	std::vector<void*> ptrs;
	for (int i = 0; i < 10; ++i)
		ptrs.push_back(res.allocate(sizeof(int)));
	EXPECT_GT(res.total_chunks(), 1u);
	for (void* p : ptrs)
		res.deallocate(p, sizeof(int));
}

TEST(PoolResource, ChunkBlocksAccessor) {
	Pool_resource res(16);
	EXPECT_EQ(res.chunk_blocks(), 16u);
}

TEST(PoolAllocator, AllocatesAndDeallocatesSingleObject) {
	Pool_allocator<int> alloc;
	int* p = alloc.allocate(1);
	ASSERT_NE(p, nullptr);
	*p = 7;
	EXPECT_EQ(*p, 7);
	alloc.deallocate(p, 1);
}

TEST(PoolAllocator, SharesResourceBetweenCopies) {
	Pool_resource shared_res(4);
	Pool_allocator<int> a(&shared_res);
	Pool_allocator<int> b(a);
	EXPECT_TRUE(a == b);
	EXPECT_EQ(a.resource(), &shared_res);
	EXPECT_EQ(b.resource(), &shared_res);
}

TEST(PoolAllocator, DifferentOwnedResourcesAreNotEqual) {
	Pool_allocator<int> a;
	Pool_allocator<int> b;
	EXPECT_TRUE(a != b);
}

TEST(PoolAllocator, RebindConstructorCopiesResourcePointer) {
	Pool_resource shared_res(4);
	Pool_allocator<int> int_alloc(&shared_res);
	Pool_allocator<double> double_alloc(int_alloc);
	EXPECT_EQ(double_alloc.resource(), &shared_res);
}

TEST(PoolAllocator, WorksWithStdVector) {
	Pool_resource res(8);
	std::vector<int, Pool_allocator<int>> v{Pool_allocator<int>(&res)};
	for (int i = 0; i < 100; ++i)
		v.push_back(i);
	ASSERT_EQ(v.size(), 100u);
	for (int i = 0; i < 100; ++i)
		EXPECT_EQ(v[i], i);
}

TEST(PoolAllocator, WorksWithStdList) {
	Pool_resource res(8);
	std::list<int, Pool_allocator<int>> l{Pool_allocator<int>(&res)};
	for (int i = 0; i < 50; ++i)
		l.push_back(i);
	EXPECT_EQ(l.size(), 50u);
	int expected = 0;
	for (int v : l)
		EXPECT_EQ(v, expected++);
}

// ===================== Monotonic_resource / Monotonic_allocator ===========

TEST(MonotonicResource, AllocateReturnsAlignedUsableMemory) {
	Monotonic_resource res(256);
	void* p = res.allocate(sizeof(double), alignof(double));
	ASSERT_NE(p, nullptr);
	EXPECT_EQ(reinterpret_cast<uintptr_t>(p) % alignof(double), 0u);
}

TEST(MonotonicResource, TotalUsedGrowsAfterAllocations) {
	Monotonic_resource res(1024);
	EXPECT_EQ(res.total_used(), 0u);
	res.allocate(64);
	EXPECT_GE(res.total_used(), 64u);
}

TEST(MonotonicResource, GrowsBeyondInitialCapacity) {
	Monotonic_resource res(16, 2.0);
	size_t initial_cap = res.total_capacity();
	// Allocate more than fits in the first chunk, to force growth.
	res.allocate(1024);
	EXPECT_GT(res.total_capacity(), initial_cap);
}

TEST(MonotonicResource, ResetKeepsCapacityButFreesUsedSpace) {
	Monotonic_resource res(1024);
	res.allocate(100);
	size_t cap_before = res.total_capacity();
	res.reset();
	EXPECT_EQ(res.total_used(), 0u);
	EXPECT_EQ(res.total_capacity(), cap_before);
}

TEST(MonotonicResource, DeallocateIsNoOp) {
	Monotonic_resource res(64);
	void* p = res.allocate(16);
	EXPECT_NO_THROW(res.deallocate(p, 16));
}

TEST(MonotonicAllocator, AllocatesUsableMemory) {
	Monotonic_allocator<int> alloc;
	int* p = alloc.allocate(4);
	ASSERT_NE(p, nullptr);
	for (int i = 0; i < 4; ++i)
		p[i] = i * i;
	for (int i = 0; i < 4; ++i)
		EXPECT_EQ(p[i], i * i);
	alloc.deallocate(p, 4); // no-op, should not crash
}

TEST(MonotonicAllocator, EqualityByUnderlyingResource) {
	Monotonic_resource shared_res;
	Monotonic_allocator<int> a(&shared_res);
	Monotonic_allocator<double> b(&shared_res);
	EXPECT_TRUE(a == b);

	Monotonic_allocator<int> c; // its own resource
	EXPECT_TRUE(a != c);
}

TEST(MonotonicAllocator, WorksWithStdVector) {
	Monotonic_resource res(1024);
	std::vector<int, Monotonic_allocator<int>> v{Monotonic_allocator<int>(&res)};
	for (int i = 0; i < 200; ++i)
		v.push_back(i);
	ASSERT_EQ(v.size(), 200u);
	EXPECT_EQ(v.front(), 0);
	EXPECT_EQ(v.back(), 199);
}

// ===================== Stack_resource / Stack_allocator ====================

TEST(StackResource, AllocatesFromInternalBufferFirst) {
	Stack_resource<256> res;
	void* p = res.allocate(32);
	ASSERT_NE(p, nullptr);
	EXPECT_FALSE(res.overflowed());
	EXPECT_GE(res.stack_used(), 32u);
	EXPECT_EQ(res.stack_cap(), 256u);
}

TEST(StackResource, FallsBackToHeapWhenBufferExhausted) {
	Stack_resource<64> res;
	// The first allocation fits, the second does not (64-byte buffer is too small for 128).
	void* small = res.allocate(32);
	void* big = res.allocate(128);
	ASSERT_NE(small, nullptr);
	ASSERT_NE(big, nullptr);
	EXPECT_TRUE(res.overflowed());
	EXPECT_GE(res.heap_allocs(), 1u);
	res.deallocate(big, 128);
	res.deallocate(small, 32);
}

TEST(StackResource, ResetRewindsCursor) {
	Stack_resource<128> res;
	res.allocate(32);
	EXPECT_GT(res.stack_used(), 0u);
	res.reset();
	EXPECT_EQ(res.stack_used(), 0u);
}

TEST(StackAllocator, AllocatesUsableMemoryFromResource) {
	Stack_resource<256> res;
	Stack_allocator<int, 256> alloc(&res);
	int* p = alloc.allocate(4);
	ASSERT_NE(p, nullptr);
	p[0] = 11;
	p[3] = 22;
	EXPECT_EQ(p[0], 11);
	EXPECT_EQ(p[3], 22);
	alloc.deallocate(p, 4);
}

TEST(StackAllocator, EqualityBySharedResourcePointer) {
	Stack_resource<128> res;
	Stack_allocator<int, 128> a(&res);
	Stack_allocator<double, 128> b(&res);
	EXPECT_TRUE(a == b);

	Stack_resource<128> other_res;
	Stack_allocator<int, 128> c(&other_res);
	EXPECT_TRUE(a != c);
}

TEST(StackAllocator, WorksWithStdVectorWithinCapacity) {
	Stack_resource<4096> res;
	std::vector<int, Stack_allocator<int, 4096>> v{Stack_allocator<int, 4096>(&res)};
	for (int i = 0; i < 20; ++i)
		v.push_back(i);
	ASSERT_EQ(v.size(), 20u);
	for (int i = 0; i < 20; ++i)
		EXPECT_EQ(v[i], i);
}

// ===================== Segregated_allocator =================================

TEST(SegregatedAllocator, AllocatesSmallObjectsThroughPool) {
	Segregated_allocator<int> alloc; // sizeof(int)=4 <= 512 (default threshold)
	int* p = alloc.allocate(1);
	ASSERT_NE(p, nullptr);
	*p = 5;
	EXPECT_EQ(*p, 5);
	alloc.deallocate(p, 1);
}

TEST(SegregatedAllocator, AllocatesLargeObjectsDirectly) {
	struct Big {
		char data[1024];
	};
	Segregated_allocator<Big, 512> alloc; // sizeof(Big) > threshold
	Big* p = alloc.allocate(1);
	ASSERT_NE(p, nullptr);
	p->data[0] = 'x';
	EXPECT_EQ(p->data[0], 'x');
	alloc.deallocate(p, 1);
}

TEST(SegregatedAllocator, WorksWithStdVector) {
	std::vector<int, Segregated_allocator<int>> v;
	for (int i = 0; i < 50; ++i)
		v.push_back(i * 2);
	ASSERT_EQ(v.size(), 50u);
	EXPECT_EQ(v[25], 50);
}

// ===================== Debug_allocator ======================================

TEST(DebugAllocator, TracksAllocationAndDeallocationCounts) {
	Debug_allocator<int> alloc;
	int* p1 = alloc.allocate(4);
	int* p2 = alloc.allocate(2);

	EXPECT_EQ(alloc.stats().alloc_calls, 2u);
	EXPECT_EQ(alloc.stats().bytes_alloc, 6 * sizeof(int));

	alloc.deallocate(p1, 4);
	EXPECT_EQ(alloc.stats().dealloc_calls, 1u);
	EXPECT_EQ(alloc.stats().bytes_dealloc, 4 * sizeof(int));
	EXPECT_TRUE(alloc.stats().has_leaks());

	alloc.deallocate(p2, 2);
	EXPECT_FALSE(alloc.stats().has_leaks());
	EXPECT_EQ(alloc.stats().live_bytes(), 0u);
}

TEST(DebugAllocator, PeakBytesTracksHighWaterMark) {
	Debug_allocator<int> alloc;
	int* p1 = alloc.allocate(10);
	int* p2 = alloc.allocate(10);
	size_t peak_after_both = alloc.stats().peak_bytes;
	alloc.deallocate(p1, 10);
	int* p3 = alloc.allocate(1); // less than the peak
	EXPECT_EQ(alloc.stats().peak_bytes, peak_after_both);
	alloc.deallocate(p2, 10);
	alloc.deallocate(p3, 1);
}

TEST(DebugAllocator, StatsAreSharedAcrossRebindCopies) {
	Debug_allocator<int> int_alloc;
	Debug_allocator<double> double_alloc(int_alloc);
	int* p = int_alloc.allocate(1);
	EXPECT_EQ(double_alloc.stats().alloc_calls, 1u);
	int_alloc.deallocate(p, 1);
}

TEST(DebugAllocator, WorksWithStdMap) {
	using MapAlloc = Debug_allocator<std::pair<const int, std::string>>;
	std::map<int, std::string, std::less<int>, MapAlloc> m;
	m[1] = "one";
	m[2] = "two";
	m[3] = "three";
	EXPECT_EQ(m.size(), 3u);
	EXPECT_EQ(m[2], "two");
	EXPECT_GT(m.get_allocator().stats().alloc_calls, 0u);
}
