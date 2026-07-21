#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <mutex>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>


// === alloc_details ===

namespace alloc_detail {
	inline constexpr size_t align_up(size_t size, size_t align) noexcept {
		return (size + align - 1) & ~(align - 1);
	}

	inline constexpr size_t min_block(size_t requested_size) noexcept {
		return requested_size < sizeof(void*) ? sizeof(void*) : requested_size;
	}
} // namespace alloc_detail


// === Pool_resource ===

class Pool_resource {
private:
	struct Free_node {
		Free_node* next;
	};

	struct Size_class {
		size_t block_size = 0;
		Free_node* head = nullptr;
		std::vector<void*> chunks;
	};

	const size_t chunk_blocks_;
	std::vector<Size_class> classes_;
	mutable std::mutex sync_mutex_;


	Size_class& get_class(size_t block_size_key) {
		for (auto& size_category : classes_)
			if (size_category.block_size == block_size_key)
				return size_category;
		classes_.push_back(Size_class{block_size_key, nullptr, {}});
		return classes_.back();
	}

	void grow(Size_class& size_category) const {
		size_t bytes = size_category.block_size * chunk_blocks_;
		uint8_t* raw_memory = static_cast<uint8_t*>(::operator new[](bytes));
		size_category.chunks.push_back(raw_memory);
		for (size_t block_index = chunk_blocks_; block_index-- > 0;) {
			auto* node = reinterpret_cast<Free_node*>(raw_memory + block_index * size_category.block_size);
			node->next = size_category.head;
			size_category.head = node;
		}
	}

public:
	explicit Pool_resource(size_t chunk_blocks = 64) : chunk_blocks_(chunk_blocks) { }

	Pool_resource(const Pool_resource&) = delete;


	~Pool_resource() {
		for (auto& size_category : classes_)
			for (auto* memory_chunk : size_category.chunks)
				::operator delete[](memory_chunk);
	}


	void* allocate(size_t element_count) {
		element_count = alloc_detail::align_up(alloc_detail::min_block(element_count), alignof(std::max_align_t));

		std::lock_guard<std::mutex> scoped_lock(sync_mutex_);
		auto& size_category = get_class(element_count);

		if (!size_category.head) {
			grow(size_category);
		}
		if (!size_category.head) {
			throw std::bad_alloc();
		}
		Free_node* node = size_category.head;
		size_category.head = node->next;

		return static_cast<void*>(node);
	}

	void deallocate(void* memory_ptr, size_t element_count) noexcept {
		if (!memory_ptr)
			return;

		element_count = alloc_detail::align_up(alloc_detail::min_block(element_count), alignof(std::max_align_t));

		std::lock_guard<std::mutex> scoped_lock(sync_mutex_);
		auto& size_category = get_class(element_count);

		auto* node = static_cast<Free_node*>(memory_ptr);
		node->next = size_category.head;
		size_category.head = node;
	}

	size_t chunk_blocks() const noexcept { return chunk_blocks_; }

	size_t total_chunks() const noexcept {
		std::lock_guard<std::mutex> scoped_lock(sync_mutex_);
		size_t total_count = 0;
		for (auto& size_category : classes_)
			total_count += size_category.chunks.size();
		return total_count;
	}


	Pool_resource& operator=(const Pool_resource&) = delete;
};


// === Pool_allocator ===

template <typename T>
class Pool_allocator {
private:
	Pool_resource* res_ = nullptr;
	std::shared_ptr<Pool_resource> own_res_;

public:
	template <typename U>
	friend class Pool_allocator;

	using value_type = T;
	using size_type = size_t;
	using difference_type = std::ptrdiff_t;

	using propagate_on_container_copy_assignment = std::true_type;
	using propagate_on_container_move_assignment = std::true_type;
	using propagate_on_container_swap = std::true_type;


	explicit Pool_allocator(Pool_resource* res = nullptr, size_t chunk_blocks = 64) {
		if (res) {
			res_ = res;
		}
		else {
			own_res_ = std::make_shared<Pool_resource>(chunk_blocks);
			res_ = own_res_.get();
		}
	}

	template <typename U>
	Pool_allocator(const Pool_allocator<U>& source_allocator) noexcept : own_res_(source_allocator.own_res_), res_(source_allocator.res_) { }

	Pool_allocator(const Pool_allocator&) noexcept = default;

	Pool_allocator(Pool_allocator&&) noexcept = default;


	T* allocate(size_t element_count) {
		if (element_count == 1)
			return static_cast<T*>(res_->allocate(sizeof(T)));
		return static_cast<T*>(::operator new(element_count * sizeof(T)));
	}

	void deallocate(T* memory_ptr, size_t element_count) noexcept {
		if (element_count == 1)
			res_->deallocate(memory_ptr, sizeof(T));
		else
			::operator delete(memory_ptr);
	}

	Pool_allocator select_on_container_copy_construction() const noexcept { return *this; }

	Pool_resource* resource() const noexcept { return res_; }


	Pool_allocator& operator=(const Pool_allocator&) noexcept = default;

	Pool_allocator& operator=(Pool_allocator&&) noexcept = default;

	template <typename U>
	friend bool operator==(const Pool_allocator& first_allocator, const Pool_allocator<U>& second_allocator) noexcept {
		return first_allocator.res_ == second_allocator.resource();
	}

	template <typename U>
	friend bool operator!=(const Pool_allocator& first_allocator, const Pool_allocator<U>& second_allocator) noexcept {
		return !(first_allocator == second_allocator);
	}
};


// === Monotonic_resource ===

class Monotonic_resource {
private:
	size_t initial_cap_;
	double grow_factor_;


	struct Chunk {
		uint8_t* data;
		size_t used;
		size_t capacity;
	};


	std::vector<Chunk> chunks_;


	void add_chunk(size_t capacity_bytes) {
		Chunk new_chunk{};
		new_chunk.data = static_cast<uint8_t*>(::operator new[](capacity_bytes));
		new_chunk.used = 0;
		new_chunk.capacity = capacity_bytes;
		chunks_.push_back(new_chunk);
	}

public:
	explicit Monotonic_resource(size_t initial_capacity = 4096, double grow_factor = 2.0) : initial_cap_(initial_capacity), grow_factor_(grow_factor) { add_chunk(initial_capacity); }

	Monotonic_resource(const Monotonic_resource&) = delete;


	~Monotonic_resource() { release(); }


	void* allocate(size_t bytes, size_t alignment = alignof(std::max_align_t)) {
		if (bytes == 0)
			bytes = 1;

		Chunk& current_chunk = chunks_.back();
		size_t space = current_chunk.capacity - current_chunk.used;
		void* ptr = current_chunk.data + current_chunk.used;

		if (std::align(alignment, bytes, ptr, space)) {
			current_chunk.used = current_chunk.capacity - space + bytes;
			return ptr;
		}

		size_t new_cap = static_cast<size_t>(std::max(static_cast<double>(chunks_.back().capacity) * grow_factor_, static_cast<double>(bytes + alignment)));
		add_chunk(new_cap);

		Chunk& fresh_chunk = chunks_.back();
		space = fresh_chunk.capacity;
		ptr = fresh_chunk.data;
		if (!std::align(alignment, bytes, ptr, space))
			throw std::bad_alloc{};
		fresh_chunk.used = fresh_chunk.capacity - space + bytes;
		return ptr;
	}

	void deallocate(void*, size_t) noexcept { }

	void release() noexcept {
		for (auto& memory_chunk : chunks_)
			::operator delete[](memory_chunk.data);
		chunks_.clear();
	}

	void reset() noexcept {
		for (auto& memory_chunk : chunks_)
			memory_chunk.used = 0;
	}

	size_t total_capacity() const noexcept {
		size_t total_count = 0;
		for (auto& memory_chunk : chunks_)
			total_count += memory_chunk.capacity;
		return total_count;
	}

	size_t total_used() const noexcept {
		size_t total_count = 0;
		for (auto& memory_chunk : chunks_)
			total_count += memory_chunk.used;
		return total_count;
	}


	Monotonic_resource& operator=(const Monotonic_resource&) = delete;
};


// === Monotonic_allocator ===

template <typename T>
class Monotonic_allocator {
private:
	Monotonic_resource* res_ = nullptr;
	std::shared_ptr<Monotonic_resource> own_res_;

public:
	template <typename U>
	friend class Monotonic_allocator;

	using value_type = T;
	using size_type = size_t;
	using difference_type = std::ptrdiff_t;

	using propagate_on_container_copy_assignment = std::false_type;
	using propagate_on_container_move_assignment = std::true_type;
	using propagate_on_container_swap = std::false_type;


	explicit Monotonic_allocator(Monotonic_resource* res = nullptr) {
		if (res) {
			res_ = res;
		}
		else {
			own_res_ = std::make_shared<Monotonic_resource>();
			res_ = own_res_.get();
		}
	}

	template <typename U>
	Monotonic_allocator(const Monotonic_allocator<U>& source_allocator) noexcept : res_(source_allocator.res_), own_res_(source_allocator.own_res_) { }

	Monotonic_allocator(const Monotonic_allocator&) noexcept = default;

	Monotonic_allocator(Monotonic_allocator&&) noexcept = default;


	T* allocate(size_t element_count) { return static_cast<T*>(res_->allocate(element_count * sizeof(T), alignof(T))); }

	void deallocate(T*, size_t) noexcept { }

	Monotonic_allocator select_on_container_copy_construction() const { return Monotonic_allocator{}; }

	Monotonic_resource* resource() const noexcept { return res_; }


	Monotonic_allocator& operator=(const Monotonic_allocator&) noexcept = default;

	Monotonic_allocator& operator=(Monotonic_allocator&&) noexcept = default;

	template <typename U>
	friend bool operator==(const Monotonic_allocator<T>& first_allocator, const Monotonic_allocator<U>& second_allocator) noexcept {
		return first_allocator.res_ == static_cast<const void*>(second_allocator.resource());
	}

	template <typename U>
	friend bool operator!=(const Monotonic_allocator<T>& first_allocator, const Monotonic_allocator<U>& second_allocator) noexcept {
		return !(first_allocator == second_allocator);
	}
};


// === Stack_resource ===

template <size_t N>
class Stack_resource {
private:
	size_t cursor_ = 0;
	size_t heap_allocs_ = 0;
	alignas(std::max_align_t) uint8_t buf_[N];


	bool is_from_stack(const void* memory_address) const noexcept { return memory_address >= buf_ && memory_address < buf_ + N; }

public:
	Stack_resource() noexcept : cursor_(0), buf_{} { }

	Stack_resource(const Stack_resource&) = delete;


	void* allocate(size_t bytes, size_t alignment = alignof(std::max_align_t)) {
		if (bytes == 0)
			bytes = 1;

		size_t space = N - cursor_;
		void* ptr = buf_ + cursor_;
		if (std::align(alignment, bytes, ptr, space)) {
			size_t bytes_used = static_cast<uint8_t*>(ptr) - buf_ + bytes;
			cursor_ = bytes_used;
			return ptr;
		}
		heap_allocs_++;
		if (alignment <= __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
			return ::operator new(bytes);
		}
		return ::operator new(bytes, std::align_val_t(alignment));
	}

	void deallocate(void* memory_ptr, size_t bytes) noexcept {
		if (is_from_stack(memory_ptr)) {
			return;
		}
		if (heap_allocs_ > 0)
			--heap_allocs_;
		::operator delete(memory_ptr);
	}

	void reset() noexcept { cursor_ = 0; }

	size_t stack_used() const noexcept { return cursor_; }

	size_t stack_cap() const noexcept { return N; }

	size_t heap_allocs() const noexcept { return heap_allocs_; }

	bool overflowed() const noexcept { return heap_allocs_ > 0; }


	Stack_resource& operator=(const Stack_resource&) = delete;
};


// === Stack_allocator ===

template <typename T, size_t N>
class Stack_allocator {
private:
	Stack_resource<N>* res_;

public:
	template <typename U, size_t M>
	friend class Stack_allocator;

	using value_type = T;
	using size_type = size_t;
	using difference_type = std::ptrdiff_t;

	using propagate_on_container_copy_assignment = std::false_type;
	using propagate_on_container_move_assignment = std::false_type;
	using propagate_on_container_swap = std::false_type;


	explicit Stack_allocator(Stack_resource<N>* res) noexcept : res_(res) { assert(res && "Stack_resource pointer must not be null"); }

	template <typename U>
	explicit Stack_allocator(const Stack_allocator<U, N>& source_allocator) noexcept : res_(source_allocator.res_) { }

	Stack_allocator(const Stack_allocator&) noexcept = default;


	T* allocate(size_t element_count) { return static_cast<T*>(res_->allocate(element_count * sizeof(T), alignof(T))); }

	void deallocate(T* memory_ptr, size_t element_count) noexcept { res_->deallocate(memory_ptr, element_count * sizeof(T)); }

	std::allocator<T> select_on_container_copy_construction() const noexcept { return {}; }

	Stack_resource<N>* resource() const noexcept { return res_; }


	template <typename U>
	struct rebind {
		using other = Stack_allocator<U, N>;
	};


	Stack_allocator& operator=(const Stack_allocator&) noexcept = default;

	template <typename U>
	friend bool operator==(const Stack_allocator<T, N>& first_allocator, const Stack_allocator<U, N>& second_allocator) noexcept {
		return first_allocator.res_ == static_cast<const void*>(second_allocator.resource());
	}

	template <typename U>
	friend bool operator!=(const Stack_allocator<T, N>& first_allocator, const Stack_allocator<U, N>& second_allocator) noexcept {
		return !(first_allocator == second_allocator);
	}
};


// === Segregated_allocator ===

template <typename T, size_t SmallThreshold = 512>
class Segregated_allocator {
private:
	Pool_allocator<T> pool_alloc_;

public:
	template <typename U, size_t S>
	friend class Segregated_allocator;

	using value_type = T;
	using size_type = size_t;
	using difference_type = std::ptrdiff_t;

	using propagate_on_container_copy_assignment = std::true_type;
	using propagate_on_container_move_assignment = std::true_type;
	using propagate_on_container_swap = std::true_type;


	Segregated_allocator() : pool_alloc_() { }

	template <typename U>
	Segregated_allocator(const Segregated_allocator<U, SmallThreshold>& source_allocator) noexcept : pool_alloc_(source_allocator.pool_alloc_) { }

	Segregated_allocator(const Segregated_allocator&) noexcept = default;


	T* allocate(size_t element_count) {
		if (element_count * sizeof(T) <= SmallThreshold)
			return pool_alloc_.allocate(element_count);
		return static_cast<T*>(::operator new(element_count * sizeof(T)));
	}

	void deallocate(T* memory_ptr, size_t element_count) noexcept {
		if (element_count * sizeof(T) <= SmallThreshold)
			pool_alloc_.deallocate(memory_ptr, element_count);
		else
			::operator delete(memory_ptr);
	}

	Segregated_allocator select_on_container_copy_construction() const noexcept { return *this; }

	Pool_resource* resource() const noexcept { return pool_alloc_.resource(); }


	template <typename U>
	struct rebind {
		using other = Segregated_allocator<U, SmallThreshold>;
	};


	Segregated_allocator& operator=(const Segregated_allocator&) noexcept = default;

	template <typename U, size_t S>
	friend bool operator==(const Segregated_allocator<T, SmallThreshold>& first_allocator, const Segregated_allocator<U, S>& second_allocator) noexcept {
		return SmallThreshold == S && first_allocator.pool_alloc_.resource() == second_allocator.resource();
	}

	template <typename U, size_t S>
	friend bool operator!=(const Segregated_allocator<T, SmallThreshold>& first_allocator, const Segregated_allocator<U, S>& second_allocator) noexcept {
		return !(first_allocator == second_allocator);
	}
};


// === Debug_allocator ===

struct Debug_stats {
	size_t alloc_calls = 0;
	size_t dealloc_calls = 0;
	size_t bytes_alloc = 0;
	size_t bytes_dealloc = 0;
	size_t peak_bytes = 0;


	size_t live_bytes() const noexcept { return bytes_alloc >= bytes_dealloc ? bytes_alloc - bytes_dealloc : 0; }

	bool has_leaks() const noexcept { return bytes_alloc != bytes_dealloc; }
};

template <typename T, typename BaseAlloc = std::allocator<T>>
class Debug_allocator {
private:
	BaseAlloc base_;
	std::shared_ptr<Debug_stats> stats_;

public:
	template <typename U, typename B>
	friend class Debug_allocator;

	using value_type = T;
	using size_type = size_t;
	using difference_type = std::ptrdiff_t;
	using Stats = Debug_stats;

	using propagate_on_container_copy_assignment = typename std::allocator_traits<BaseAlloc>::propagate_on_container_copy_assignment;
	using propagate_on_container_move_assignment = typename std::allocator_traits<BaseAlloc>::propagate_on_container_move_assignment;
	using propagate_on_container_swap = typename std::allocator_traits<BaseAlloc>::propagate_on_container_swap;


	Debug_allocator() : stats_(std::make_shared<Debug_stats>()) { }

	explicit Debug_allocator(BaseAlloc base) : base_(std::move(base)), stats_(std::make_shared<Debug_stats>()) { }

	template <typename U, typename B>
	Debug_allocator(const Debug_allocator<U, B>& source_allocator) noexcept : base_(source_allocator.base_), stats_(source_allocator.stats_) { }


	T* allocate(size_t element_count) {
		T* allocated_ptr = std::allocator_traits<BaseAlloc>::allocate(base_, element_count);
		stats_->alloc_calls++;
		stats_->bytes_alloc += element_count * sizeof(T);
		if (stats_->live_bytes() > stats_->peak_bytes)
			stats_->peak_bytes = stats_->live_bytes();
		return allocated_ptr;
	}

	void deallocate(T* memory_ptr, size_t element_count) noexcept {
		std::allocator_traits<BaseAlloc>::deallocate(base_, memory_ptr, element_count);
		stats_->dealloc_calls++;
		stats_->bytes_dealloc += element_count * sizeof(T);
	}

	Debug_allocator select_on_container_copy_construction() const {
		Debug_allocator copy_allocator;
		copy_allocator.base_ = std::allocator_traits<BaseAlloc>::select_on_container_copy_construction(base_);
		copy_allocator.stats_ = stats_;
		return copy_allocator;
	}

	const Debug_stats& stats() const noexcept { return *stats_; }


	template <typename U>
	struct rebind {
		using other = Debug_allocator<U, typename std::allocator_traits<BaseAlloc>::template rebind_alloc<U>>;
	};


	template <typename U, typename B>
	friend bool operator==(const Debug_allocator<T, BaseAlloc>& first_allocator, const Debug_allocator<U, B>& second_allocator) noexcept {
		return &first_allocator.stats() == &second_allocator.stats();
	}

	template <typename U, typename B>
	friend bool operator!=(const Debug_allocator<T, BaseAlloc>& first_allocator, const Debug_allocator<U, B>& second_allocator) noexcept {
		return !(first_allocator == second_allocator);
	}
};