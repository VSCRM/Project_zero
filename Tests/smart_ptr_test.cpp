// Unit tests for Smart_ptr/Smart_ptr.h
// Covers: Unique_ptr (+arrays, +custom deleter), Shared_ptr, Weak_ptr,
// make_unique/make_shared/allocate_shared, correctness of reference counting and destructor calls.

#include "Smart_ptr.h"
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

	// Helper class to verify that the destructor is actually called exactly once.
	struct DtorCounter {
		static inline int alive = 0;
		static inline int total_destroyed = 0;

		DtorCounter() { ++alive; }
		~DtorCounter() {
			--alive;
			++total_destroyed;
		}
	};

	struct DtorTestFixtureResetGuard {
		DtorTestFixtureResetGuard() {
			DtorCounter::alive = 0;
			DtorCounter::total_destroyed = 0;
		}
	};

} // namespace

// ============================= Unique_ptr ===================================

TEST(UniquePtr, DefaultConstructedIsEmpty) {
	Unique_ptr<int> p;
	EXPECT_FALSE(static_cast<bool>(p));
	EXPECT_EQ(p.get(), nullptr);
}

TEST(UniquePtr, OwnsPassedRawPointer) {
	Unique_ptr<int> p(new int(42));
	ASSERT_TRUE(static_cast<bool>(p));
	EXPECT_EQ(*p, 42);
}

TEST(UniquePtr, DestructorFreesResource) {
	DtorTestFixtureResetGuard guard;
	(void)guard;
	{
		Unique_ptr<DtorCounter> p(new DtorCounter());
		EXPECT_EQ(DtorCounter::alive, 1);
	}
	EXPECT_EQ(DtorCounter::alive, 0);
	EXPECT_EQ(DtorCounter::total_destroyed, 1);
}

TEST(UniquePtr, MoveConstructorTransfersOwnership) {
	Unique_ptr<int> a(new int(5));
	Unique_ptr<int> b(std::move(a));
	EXPECT_EQ(a.get(), nullptr);
	ASSERT_TRUE(static_cast<bool>(b));
	EXPECT_EQ(*b, 5);
}

TEST(UniquePtr, MoveAssignmentReleasesOldResource) {
	DtorTestFixtureResetGuard guard;
	(void)guard;
	Unique_ptr<DtorCounter> a(new DtorCounter());
	Unique_ptr<DtorCounter> b(new DtorCounter());
	EXPECT_EQ(DtorCounter::alive, 2);
	b = std::move(a);
	// b's old resource must have been freed, and a's resource moved into b.
	EXPECT_EQ(DtorCounter::alive, 1);
	EXPECT_EQ(a.get(), nullptr);
}

TEST(UniquePtr, ReleaseGivesUpOwnershipWithoutDeleting) {
	DtorTestFixtureResetGuard guard;
	(void)guard;
	Unique_ptr<DtorCounter> p(new DtorCounter());
	DtorCounter* raw = p.release();
	EXPECT_EQ(p.get(), nullptr);
	EXPECT_EQ(DtorCounter::alive, 1); // still alive, since ownership was released, not destroyed
	delete raw;
	EXPECT_EQ(DtorCounter::alive, 0);
}

TEST(UniquePtr, ResetDestroysPreviousResource) {
	DtorTestFixtureResetGuard guard;
	(void)guard;
	Unique_ptr<DtorCounter> p(new DtorCounter());
	EXPECT_EQ(DtorCounter::alive, 1);
	p.reset(new DtorCounter());
	EXPECT_EQ(DtorCounter::alive, 1); // the old one died, the new one is alive
	p.reset();
	EXPECT_EQ(DtorCounter::alive, 0);
}

TEST(UniquePtr, SwapExchangesOwnedPointers) {
	Unique_ptr<int> a(new int(1));
	Unique_ptr<int> b(new int(2));
	a.swap(b);
	EXPECT_EQ(*a, 2);
	EXPECT_EQ(*b, 1);
}

TEST(UniquePtr, ArrowAndDereferenceOperators) {
	struct Point {
		int x = 1, y = 2;
	};
	Unique_ptr<Point> p(new Point());
	EXPECT_EQ(p->x, 1);
	EXPECT_EQ((*p).y, 2);
}

TEST(UniquePtr, CustomDeleterIsInvoked) {
	bool deleter_called = false;
	auto deleter = [&deleter_called](int* ptr) {
		deleter_called = true;
		delete ptr;
	};
	{ Unique_ptr<int, decltype(deleter)> p(new int(9), deleter); }
	EXPECT_TRUE(deleter_called);
}

TEST(UniquePtr, ArraySpecializationIndexingAndDeleteArray) {
	Unique_ptr<int[]> arr(new int[5]{0, 1, 2, 3, 4});
	for (int i = 0; i < 5; ++i)
		EXPECT_EQ(arr[i], i);
}

TEST(UniquePtr, MakeUniqueConstructsObjectWithArgs) {
	auto p = make_unique<std::string>("hello");
	ASSERT_TRUE(static_cast<bool>(p));
	EXPECT_EQ(*p, "hello");
}

TEST(UniquePtr, MakeUniqueArrayVersion) {
	auto arr = make_unique<int[]>(10);
	for (int i = 0; i < 10; ++i)
		EXPECT_EQ(arr[i], 0); // value-initialized
	arr[3] = 99;
	EXPECT_EQ(arr[3], 99);
}

TEST(UniquePtr, MakeUniqueWithAllocUsesAllocatorDeleter) {
	std::allocator<std::string> alloc;
	auto p = make_unique_with_alloc<std::string>(alloc, "from-alloc");
	ASSERT_TRUE(static_cast<bool>(p));
	EXPECT_EQ(*p, "from-alloc");
}

// ============================= Shared_ptr ===================================

TEST(SharedPtr, DefaultConstructedIsEmptyWithZeroUseCount) {
	Shared_ptr<int> p;
	EXPECT_FALSE(static_cast<bool>(p));
	EXPECT_EQ(p.use_count(), 0);
}

TEST(SharedPtr, ConstructedFromRawPointerHasUseCountOne) {
	Shared_ptr<int> p(new int(10));
	EXPECT_EQ(p.use_count(), 1);
	EXPECT_TRUE(p.unique());
	EXPECT_EQ(*p, 10);
}

TEST(SharedPtr, CopyIncrementsUseCount) {
	Shared_ptr<int> a(new int(1));
	Shared_ptr<int> b = a;
	EXPECT_EQ(a.use_count(), 2);
	EXPECT_EQ(b.use_count(), 2);
	EXPECT_FALSE(a.unique());
	EXPECT_EQ(a.get(), b.get());
}

TEST(SharedPtr, DestructionDecrementsUseCountAndFreesAtZero) {
	DtorTestFixtureResetGuard guard;
	(void)guard;
	Shared_ptr<DtorCounter> a(new DtorCounter());
	{
		Shared_ptr<DtorCounter> b = a;
		EXPECT_EQ(a.use_count(), 2);
		EXPECT_EQ(DtorCounter::alive, 1);
	}
	EXPECT_EQ(a.use_count(), 1);
	EXPECT_EQ(DtorCounter::alive, 1);
	a.reset();
	EXPECT_EQ(DtorCounter::alive, 0);
}

TEST(SharedPtr, MoveTransfersOwnershipWithoutIncrementingCount) {
	Shared_ptr<int> a(new int(1));
	Shared_ptr<int> b(std::move(a));
	EXPECT_EQ(b.use_count(), 1);
	EXPECT_FALSE(static_cast<bool>(a));
}

TEST(SharedPtr, ResetReplacesManagedObject) {
	Shared_ptr<int> p(new int(1));
	p.reset(new int(2));
	EXPECT_EQ(*p, 2);
	EXPECT_EQ(p.use_count(), 1);
}

TEST(SharedPtr, SwapExchangesControlBlocks) {
	Shared_ptr<int> a(new int(1));
	Shared_ptr<int> b(new int(2));
	a.swap(b);
	EXPECT_EQ(*a, 2);
	EXPECT_EQ(*b, 1);
}

TEST(SharedPtr, CustomDeleterCalledOnDestruction) {
	bool deleter_called = false;
	{
		Shared_ptr<int> p(new int(1), [&deleter_called](int* ptr) {
			deleter_called = true;
			delete ptr;
		});
	}
	EXPECT_TRUE(deleter_called);
}

TEST(SharedPtr, EqualityOperators) {
	Shared_ptr<int> a(new int(1));
	Shared_ptr<int> b = a;
	Shared_ptr<int> c(new int(2));
	EXPECT_TRUE(a == b);
	EXPECT_TRUE(a != c);
	EXPECT_TRUE(Shared_ptr<int>{} == nullptr);
	EXPECT_TRUE(a != nullptr);
}

TEST(SharedPtr, ConstructedFromUniquePtrTransfersOwnership) {
	Unique_ptr<int> u(new int(77));
	Shared_ptr<int> s(std::move(u));
	EXPECT_FALSE(static_cast<bool>(u));
	ASSERT_TRUE(static_cast<bool>(s));
	EXPECT_EQ(*s, 77);
	EXPECT_EQ(s.use_count(), 1);
}

TEST(SharedPtr, MakeSharedConstructsObjectWithArgs) {
	auto p = make_shared<std::string>("shared-hello");
	ASSERT_TRUE(static_cast<bool>(p));
	EXPECT_EQ(*p, "shared-hello");
	EXPECT_EQ(p.use_count(), 1);
}

TEST(SharedPtr, AllocateSharedUsesProvidedAllocator) {
	std::allocator<int> alloc;
	auto p = ::allocate_shared<int>(alloc, 123); // explicitly avoid ADL ambiguity with std::allocate_shared
	ASSERT_TRUE(static_cast<bool>(p));
	EXPECT_EQ(*p, 123);
}

TEST(SharedPtr, ArraySpecializationIndexingAndDeleteArray) {
	Shared_ptr<int[]> arr(new int[4]{10, 20, 30, 40});
	for (int i = 0; i < 4; ++i)
		EXPECT_EQ(arr[i], (i + 1) * 10);
}

// ============================= Weak_ptr ======================================

TEST(WeakPtr, DefaultConstructedIsExpired) {
	Weak_ptr<int> w;
	EXPECT_TRUE(w.expired());
	EXPECT_EQ(w.use_count(), 0);
}

TEST(WeakPtr, ObservesSharedPtrWithoutAffectingUseCount) {
	Shared_ptr<int> s(new int(1));
	Weak_ptr<int> w(s);
	EXPECT_EQ(s.use_count(), 1); // a weak reference does not count towards use_count
	EXPECT_FALSE(w.expired());
	EXPECT_EQ(w.use_count(), 1);
}

TEST(WeakPtr, LockReturnsValidSharedPtrWhileAlive) {
	Shared_ptr<int> s(new int(55));
	Weak_ptr<int> w(s);
	Shared_ptr<int> locked = w.lock();
	ASSERT_TRUE(static_cast<bool>(locked));
	EXPECT_EQ(*locked, 55);
	EXPECT_EQ(s.use_count(), 2);
}

TEST(WeakPtr, ExpiresAfterAllSharedPtrsDestroyed) {
	Weak_ptr<int> w;
	{
		Shared_ptr<int> s(new int(1));
		w = s;
		EXPECT_FALSE(w.expired());
	}
	EXPECT_TRUE(w.expired());
	EXPECT_EQ(w.lock().get(), nullptr);
}

TEST(WeakPtr, ConstructingSharedFromExpiredWeakThrows) {
	Weak_ptr<int> w;
	{
		Shared_ptr<int> s(new int(1));
		w = s;
	}
	EXPECT_THROW(Shared_ptr<int>{w}, std::bad_weak_ptr);
}

TEST(WeakPtr, ResetClearsObservedObject) {
	Shared_ptr<int> s(new int(1));
	Weak_ptr<int> w(s);
	w.reset();
	EXPECT_TRUE(w.expired());
}

TEST(WeakPtr, SwapExchangesObservedObjects) {
	Shared_ptr<int> s1(new int(1));
	Shared_ptr<int> s2(new int(2));
	Weak_ptr<int> w1(s1);
	Weak_ptr<int> w2(s2);
	w1.swap(w2);
	EXPECT_EQ(*w1.lock(), 2);
	EXPECT_EQ(*w2.lock(), 1);
}

// ============================= Free swap functions =============================

TEST(FreeSwap, SwapsUniquePtrs) {
	Unique_ptr<int> a(new int(1));
	Unique_ptr<int> b(new int(2));
	swap(a, b);
	EXPECT_EQ(*a, 2);
	EXPECT_EQ(*b, 1);
}

TEST(FreeSwap, SwapsSharedPtrs) {
	Shared_ptr<int> a(new int(1));
	Shared_ptr<int> b(new int(2));
	swap(a, b);
	EXPECT_EQ(*a, 2);
	EXPECT_EQ(*b, 1);
}

TEST(FreeSwap, SwapsWeakPtrs) {
	Shared_ptr<int> s1(new int(1));
	Shared_ptr<int> s2(new int(2));
	Weak_ptr<int> a(s1);
	Weak_ptr<int> b(s2);
	swap(a, b);
	EXPECT_EQ(*a.lock(), 2);
	EXPECT_EQ(*b.lock(), 1);
}

// ============================= Vector of shared owners =======================

TEST(SharedPtr, VectorOfSharedPtrsSharesOwnership) {
	DtorTestFixtureResetGuard guard;
	(void)guard;
	Shared_ptr<DtorCounter> original(new DtorCounter());
	{
		std::vector<Shared_ptr<DtorCounter>> holders;
		for (int i = 0; i < 5; ++i)
			holders.push_back(original);
		EXPECT_EQ(original.use_count(), 6);
		EXPECT_EQ(DtorCounter::alive, 1);
	}
	EXPECT_EQ(original.use_count(), 1);
	EXPECT_EQ(DtorCounter::alive, 1);
}
