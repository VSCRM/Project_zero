#pragma once
#include <algorithm>
#include <atomic>
#include <cassert>
#include <exception>
#include <functional>
#include <list>
#include <memory>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>


#ifndef _NODISCARD
#define _NODISCARD [[nodiscard]]
#endif
#ifndef _DEPRECATED
#define _DEPRECATED [[deprecated]]
#endif


// === SMARTPTR_API: __declspec(dllexport) ===
#ifdef _MSC_VER
#define SMARTPTR_API __declspec(dllexport)
#else
#define SMARTPTR_API
#endif


// === Auto_ptr ===

#if defined(_MSVC_LANG) && _MSVC_LANG < 201703L
template <typename T>
struct SMARTPTR_API Auto_ptr_ref {
	T* raw_pointer;


	explicit Auto_ptr_ref(T* raw_ptr) : raw_pointer(raw_ptr) { }
};

template <typename T>
class SMARTPTR_API Auto_ptr {
	T* raw_pointer;

public:
	using element_type = T;


	explicit Auto_ptr(T* ptr = nullptr) noexcept : raw_pointer(ptr) { }

	Auto_ptr(Auto_ptr& other) noexcept : raw_pointer(other.release()) { }

	Auto_ptr(Auto_ptr_ref<T> other) noexcept : raw_pointer(other.raw_pointer) { other.raw_pointer = nullptr; }

	template <typename U>
	Auto_ptr(Auto_ptr<U>& other) noexcept : raw_pointer(other.release()) { }


	~Auto_ptr() { delete raw_pointer; }


	_NODISCARD T* get() const noexcept { return raw_pointer; }

	_NODISCARD T* release() noexcept {
		T* released_ptr = raw_pointer;
		raw_pointer = nullptr;
		return released_ptr;
	}

	void reset(T* ptr = nullptr) noexcept {
		if (ptr != raw_pointer)
			delete raw_pointer;
		raw_pointer = ptr;
	}


	template <typename U>
	operator Auto_ptr<U>() noexcept {
		return Auto_ptr<U>(*this);
	}

	template <typename U>
	operator Auto_ptr_ref<U>() noexcept {
		Auto_ptr_ref<U> proxy_ref(raw_pointer);
		raw_pointer = nullptr;
		return proxy_ref;
	}

	Auto_ptr& operator=(Auto_ptr& other) noexcept {
		reset(other.release());
		return *this;
	}

	template <typename U>
	Auto_ptr& operator=(Auto_ptr<U>& other) noexcept {
		reset(other.release());
		return *this;
	}

	Auto_ptr& operator=(Auto_ptr_ref<T> other) noexcept {
		T* transferred_ptr = other.raw_pointer;
		other.raw_pointer = nullptr;
		reset(transferred_ptr);
		return *this;
	}

	_NODISCARD T& operator*() const noexcept {
		assert(raw_pointer);
		return *raw_pointer;
	}

	_NODISCARD T* operator->() const noexcept {
		assert(raw_pointer);
		return raw_pointer;
	}
};

template <>
class SMARTPTR_API Auto_ptr<void> {
public:
	using element_type = void;
};
#endif


// === Deleters ===

template <typename T>
struct SMARTPTR_API Default_deleter {
	constexpr Default_deleter() noexcept = default;

	template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
	constexpr Default_deleter(const Default_deleter<U>&) noexcept { }

	constexpr void operator()(T* ptr) const noexcept { delete ptr; }
};

template <typename T>
struct SMARTPTR_API Default_deleter<T[]> {
	constexpr void operator()(T* ptr) const noexcept { delete[] ptr; }
};

template <typename T, typename Alloc = std::allocator<T>>
struct SMARTPTR_API Allocator_deleter {
	using alloc_traits = std::allocator_traits<Alloc>;
	Alloc backing_allocator;


	explicit Allocator_deleter(const Alloc& source_allocator = Alloc()) noexcept : backing_allocator(source_allocator) { }


	void operator()(T* ptr) noexcept {
		if (ptr) {
			alloc_traits::destroy(backing_allocator, ptr);
			alloc_traits::deallocate(backing_allocator, ptr, 1);
		}
	}
};


// === Unique_ptr ===

template <typename T, typename Deleter = Default_deleter<T>>
class SMARTPTR_API Unique_ptr {
	T* raw_pointer;
	Deleter resource_deleter;

public:
	using element_type = T;
	using pointer_type = T*;
	using deleter_type = Deleter;


	constexpr Unique_ptr() noexcept : raw_pointer(nullptr), resource_deleter() { }

	constexpr Unique_ptr(std::nullptr_t) noexcept : raw_pointer(nullptr), resource_deleter() { }

	constexpr explicit Unique_ptr(T* ptr) noexcept : raw_pointer(ptr), resource_deleter() { }

	Unique_ptr(T* ptr, const Deleter& del) noexcept : raw_pointer(ptr), resource_deleter(del) { }

	Unique_ptr(T* ptr, Deleter&& del) noexcept : raw_pointer(ptr), resource_deleter(std::move(del)) { }

	Unique_ptr(Unique_ptr&& other) noexcept : raw_pointer(other.release()), resource_deleter(std::move(other.resource_deleter)) { }

	template <typename U, typename E, typename = std::enable_if_t<std::is_convertible_v<typename Unique_ptr<U, E>::pointer_type, T*>>>
	Unique_ptr(Unique_ptr<U, E>&& other) noexcept : raw_pointer(other.release()), resource_deleter(std::move(other.get_deleter())) { }

	Unique_ptr(const Unique_ptr&) = delete;


	~Unique_ptr() noexcept {
		if (raw_pointer)
			resource_deleter(raw_pointer);
	}


	_NODISCARD T* release() noexcept { return std::exchange(raw_pointer, nullptr); }

	void reset(T* ptr = nullptr) noexcept {
		T* previous_ptr = std::exchange(raw_pointer, ptr);
		if (previous_ptr)
			resource_deleter(previous_ptr);
	}

	void swap(Unique_ptr& other) noexcept {
		std::swap(raw_pointer, other.raw_pointer);
		std::swap(resource_deleter, other.resource_deleter);
	}

	_NODISCARD constexpr T* get() const noexcept { return raw_pointer; }

	_NODISCARD constexpr Deleter& get_deleter() noexcept { return resource_deleter; }

	_NODISCARD constexpr const Deleter& get_deleter() const noexcept { return resource_deleter; }


	Unique_ptr& operator=(const Unique_ptr&) = delete;

	Unique_ptr& operator=(Unique_ptr&& other) noexcept {
		if (this != &other) {
			reset(other.release());
			resource_deleter = std::move(other.resource_deleter);
		}
		return *this;
	}

	template <typename U, typename E, typename = std::enable_if_t<std::is_convertible_v<typename Unique_ptr<U, E>::pointer_type, T*>>>
	Unique_ptr& operator=(Unique_ptr<U, E>&& other) noexcept {
		reset(other.release());
		resource_deleter = std::move(other.get_deleter());
		return *this;
	}

	Unique_ptr& operator=(std::nullptr_t) noexcept {
		reset();
		return *this;
	}

	_NODISCARD T& operator*() const noexcept {
		assert(raw_pointer);
		return *raw_pointer;
	}

	_NODISCARD T* operator->() const noexcept {
		assert(raw_pointer);
		return raw_pointer;
	}

	constexpr explicit operator bool() const noexcept { return raw_pointer != nullptr; }
};

template <typename T, typename Deleter>
class SMARTPTR_API Unique_ptr<T[], Deleter> {
	T* raw_pointer;
	Deleter resource_deleter;

public:
	using element_type = T;
	using pointer_type = T*;
	using deleter_type = Deleter;


	constexpr Unique_ptr() noexcept : raw_pointer(nullptr), resource_deleter() { }

	constexpr Unique_ptr(std::nullptr_t) noexcept : raw_pointer(nullptr), resource_deleter() { }

	explicit Unique_ptr(T* ptr) noexcept : raw_pointer(ptr), resource_deleter() { }

	Unique_ptr(T* ptr, const Deleter& del) noexcept : raw_pointer(ptr), resource_deleter(del) { }

	Unique_ptr(T* ptr, Deleter&& del) noexcept : raw_pointer(ptr), resource_deleter(std::move(del)) { }

	Unique_ptr(Unique_ptr&& other) noexcept : raw_pointer(other.release()), resource_deleter(std::move(other.resource_deleter)) { }

	Unique_ptr(const Unique_ptr&) = delete;


	~Unique_ptr() noexcept {
		if (raw_pointer)
			resource_deleter(raw_pointer);
	}


	_NODISCARD T* release() noexcept { return std::exchange(raw_pointer, nullptr); }

	void reset(T* ptr = nullptr) noexcept {
		T* previous_ptr = std::exchange(raw_pointer, ptr);
		if (previous_ptr)
			resource_deleter(previous_ptr);
	}

	void swap(Unique_ptr& other) noexcept {
		std::swap(raw_pointer, other.raw_pointer);
		std::swap(resource_deleter, other.resource_deleter);
	}

	_NODISCARD constexpr T* get() const noexcept { return raw_pointer; }

	_NODISCARD Deleter& get_deleter() noexcept { return resource_deleter; }

	_NODISCARD constexpr const Deleter& get_deleter() const noexcept { return resource_deleter; }


	Unique_ptr& operator=(const Unique_ptr&) = delete;

	Unique_ptr& operator=(Unique_ptr&& other) noexcept {
		if (this != &other) {
			reset(other.release());
			resource_deleter = std::move(other.resource_deleter);
		}
		return *this;
	}

	Unique_ptr& operator=(std::nullptr_t) noexcept {
		reset();
		return *this;
	}

	constexpr explicit operator bool() const noexcept { return raw_pointer != nullptr; }

	_NODISCARD T& operator[](size_t i) const noexcept {
		assert(raw_pointer);
		return raw_pointer[i];
	}
};


// === Factory for Unique_ptr ===

template <typename T, typename... Args>
_NODISCARD SMARTPTR_API std::enable_if_t<!std::is_array_v<T>, Unique_ptr<T>> make_unique(Args&&... args) {
	return Unique_ptr<T>(new T(std::forward<Args>(args)...));
}

template <typename T>
_NODISCARD SMARTPTR_API std::enable_if_t<std::is_array_v<T> && std::extent_v<T> == 0, Unique_ptr<T>> make_unique(size_t element_count) {
	return Unique_ptr<T>(new std::remove_extent_t<T>[element_count]());
}

template <typename T, typename... Args>
std::enable_if_t<std::is_array_v<T> && std::extent_v<T> != 0, Unique_ptr<T>> make_unique(Args&&...) = delete;

template <typename T, typename Alloc, typename... Args>
_NODISCARD SMARTPTR_API std::enable_if_t<!std::is_array_v<T>, Unique_ptr<T, Allocator_deleter<T, typename std::allocator_traits<Alloc>::template rebind_alloc<T>>>> make_unique_with_alloc(Alloc alloc_in, Args&&... args) {
	using rebound_alloc_type = typename std::allocator_traits<Alloc>::template rebind_alloc<T>;
	using alloc_traits_type = std::allocator_traits<rebound_alloc_type>;
	using allocator_deleter_type = Allocator_deleter<T, rebound_alloc_type>;
	rebound_alloc_type rebound_allocator{alloc_in};
	T* allocated_ptr = alloc_traits_type::allocate(rebound_allocator, 1);
	try {
		alloc_traits_type::construct(rebound_allocator, allocated_ptr, std::forward<Args>(args)...);
	}
	catch (...) {
		alloc_traits_type::deallocate(rebound_allocator, allocated_ptr, 1);
		throw;
	}
	return Unique_ptr<T, allocator_deleter_type>(allocated_ptr, allocator_deleter_type{rebound_allocator});
}


// === Shared_ptr_storage (control block) ===

#pragma warning(push)
#pragma warning(disable : 4251)
template <typename T>
class Shared_ptr;

template <typename T>
class Weak_ptr;

template <typename T>
struct SMARTPTR_API Shared_ptr_storage {
	T* managed_resource;
	std::atomic<long> shared_ref_count;
	std::atomic<long> weak_ref_count;
	std::function<void(T*)> destroy_fn;

private:
	void release_implicit_weak() noexcept {
		if (weak_ref_count.fetch_sub(1, std::memory_order_acq_rel) == 1)
			delete this;
	}

public:
	template <typename Del>
	Shared_ptr_storage(T* managed_resource, Del&& deleter_fn) : managed_resource(managed_resource), shared_ref_count(1), weak_ref_count(1), destroy_fn(std::forward<Del>(deleter_fn)) { }


	void add_shared() noexcept { shared_ref_count.fetch_add(1, std::memory_order_relaxed); }

	bool try_add_shared() noexcept {
		long current_ref_count = shared_ref_count.load(std::memory_order_relaxed);
		while (current_ref_count > 0) {
			if (shared_ref_count.compare_exchange_weak(current_ref_count, current_ref_count + 1, std::memory_order_acq_rel, std::memory_order_relaxed))
				return true;
		}
		return false;
	}

	void release_shared() noexcept {
		if (shared_ref_count.fetch_sub(1, std::memory_order_acq_rel) == 1) {
			if (managed_resource && destroy_fn) {
				destroy_fn(managed_resource);
				managed_resource = nullptr;
			}
			release_implicit_weak();
		}
	}

	void add_weak() noexcept { weak_ref_count.fetch_add(1, std::memory_order_relaxed); }

	void release_weak() noexcept {
		if (weak_ref_count.fetch_sub(1, std::memory_order_acq_rel) == 1)
			delete this;
	}
};
#pragma warning(pop)


// === Weak_ptr ===

template <typename T>
class SMARTPTR_API Weak_ptr {
	template <typename U>
	friend class Shared_ptr;

	template <typename U>
	friend class Weak_ptr;

	Shared_ptr_storage<T>* control_block = nullptr;

public:
	constexpr Weak_ptr() noexcept = default;

	Weak_ptr(const Shared_ptr<T>& source_shared) noexcept : control_block(source_shared.control_block) {
		if (control_block)
			control_block->add_weak();
	}

	Weak_ptr(const Weak_ptr& other) noexcept : control_block(other.control_block) {
		if (control_block)
			control_block->add_weak();
	}

	Weak_ptr(Weak_ptr&& other) noexcept : control_block(other.control_block) { other.control_block = nullptr; }

	template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
	Weak_ptr(const Shared_ptr<U>& source_shared) noexcept : control_block(reinterpret_cast<Shared_ptr_storage<T>*>(source_shared.control_block)) {
		if (control_block)
			control_block->add_weak();
	}


	~Weak_ptr() {
		if (control_block)
			control_block->release_weak();
	}


	_NODISCARD bool expired() const noexcept { return !control_block || control_block->shared_ref_count.load(std::memory_order_acquire) == 0; }

	_NODISCARD long use_count() const noexcept { return control_block ? control_block->shared_ref_count.load(std::memory_order_acquire) : 0; }

	_NODISCARD Shared_ptr<T> lock() const noexcept {
		if (control_block && control_block->try_add_shared()) {
			Shared_ptr<T> locked_ptr;
			locked_ptr.control_block = control_block;
			return locked_ptr;
		}
		return Shared_ptr<T>{};
	}

	void reset() noexcept {
		if (control_block)
			control_block->release_weak();
		control_block = nullptr;
	}

	void swap(Weak_ptr& other) noexcept { std::swap(control_block, other.control_block); }

	_NODISCARD void* get_storage() const noexcept { return control_block; }


	Weak_ptr& operator=(const Weak_ptr& other) noexcept {
		if (this != &other) {
			if (control_block)
				control_block->release_weak();
			control_block = other.control_block;
			if (control_block)
				control_block->add_weak();
		}
		return *this;
	}

	Weak_ptr& operator=(Weak_ptr&& other) noexcept {
		if (this != &other) {
			if (control_block)
				control_block->release_weak();
			control_block = other.control_block;
			other.control_block = nullptr;
		}
		return *this;
	}

	Weak_ptr& operator=(const Shared_ptr<T>& source_shared) noexcept {
		if (control_block)
			control_block->release_weak();
		control_block = source_shared.control_block;
		if (control_block)
			control_block->add_weak();
		return *this;
	}
};


// === Shared_ptr ===

template <typename T>
class SMARTPTR_API Shared_ptr {
	friend class Weak_ptr<T>;
	template <typename U>
	friend class Shared_ptr;
	template <typename U>
	friend class Weak_ptr;

	Shared_ptr_storage<T>* control_block = nullptr;

public:
	using element_type = T;


	constexpr Shared_ptr() noexcept = default;

	constexpr Shared_ptr(std::nullptr_t) noexcept : control_block(nullptr) { }

	explicit Shared_ptr(T* ptr) : control_block(nullptr) {
		if (ptr)
			control_block = new Shared_ptr_storage<T>(ptr, [](T* raw_ptr) { delete raw_ptr; });
	}

	template <typename Del, typename = std::enable_if_t<std::is_invocable_v<Del, T*>>>
	Shared_ptr(T* ptr, Del&& custom_deleter) : control_block(nullptr) {
		if (ptr)
			control_block = new Shared_ptr_storage<T>(ptr, std::forward<Del>(custom_deleter));
	}

	Shared_ptr(const Shared_ptr& other) noexcept : control_block(other.control_block) {
		if (control_block)
			control_block->add_shared();
	}

	template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
	Shared_ptr(const Shared_ptr<U>& other) noexcept : control_block(reinterpret_cast<Shared_ptr_storage<T>*>(other.control_block)) {
		if (control_block)
			control_block->add_shared();
	}

	Shared_ptr(Shared_ptr&& other) noexcept : control_block(other.control_block) { other.control_block = nullptr; }

	template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
	Shared_ptr(Shared_ptr<U>&& other) noexcept : control_block(reinterpret_cast<Shared_ptr_storage<T>*>(other.control_block)) {
		other.control_block = nullptr;
	}

	explicit Shared_ptr(const Weak_ptr<T>& source_weak) {
		if (!source_weak.control_block || !source_weak.control_block->try_add_shared())
			throw std::bad_weak_ptr{};
		control_block = source_weak.control_block;
	}

	template <typename U, typename Del, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
	Shared_ptr(Unique_ptr<U, Del>&& source_unique) : control_block(nullptr) {
		if (source_unique) {
			Del captured_deleter = std::move(source_unique.get_deleter());
			T* managed_ptr = static_cast<T*>(source_unique.get());
			control_block = new Shared_ptr_storage<T>(managed_ptr, [captured_deleter = std::move(captured_deleter)](T* raw_ptr) mutable { captured_deleter(static_cast<U*>(raw_ptr)); });
			(void)source_unique.release();
		}
	}


	~Shared_ptr() {
		if (control_block)
			control_block->release_shared();
	}


	_NODISCARD T* get() const noexcept { return control_block ? control_block->managed_resource : nullptr; }

	_NODISCARD long use_count() const noexcept { return control_block ? control_block->shared_ref_count.load(std::memory_order_acquire) : 0; }

	_NODISCARD bool unique() const noexcept { return use_count() == 1; }

	void* get_storage() const noexcept { return control_block; }

	void reset(T* ptr = nullptr) { Shared_ptr(ptr).swap(*this); }

	template <typename Del, typename = std::enable_if_t<std::is_invocable_v<Del, T*>>>
	void reset(T* ptr, Del&& custom_deleter) {
		Shared_ptr replacement(ptr, std::forward<Del>(custom_deleter));
		replacement.swap(*this);
	}

	void swap(Shared_ptr& other) noexcept { std::swap(control_block, other.control_block); }


	Shared_ptr& operator=(const Shared_ptr& other) noexcept {
		if (this != &other) {
			Shared_ptr_storage<T>* previous_block = control_block;
			control_block = other.control_block;
			if (control_block)
				control_block->add_shared();
			if (previous_block)
				previous_block->release_shared();
		}
		return *this;
	}

	Shared_ptr& operator=(Shared_ptr&& other) noexcept {
		if (this != &other) {
			if (control_block)
				control_block->release_shared();
			control_block = other.control_block;
			other.control_block = nullptr;
		}
		return *this;
	}

	Shared_ptr& operator=(std::nullptr_t) noexcept {
		reset();
		return *this;
	}

	_NODISCARD T& operator*() const noexcept {
		assert(get());
		return *get();
	}

	_NODISCARD T* operator->() const noexcept {
		assert(get());
		return get();
	}

	_NODISCARD explicit operator bool() const noexcept { return control_block != nullptr; }
};

template <typename T, typename U>
bool operator==(const Shared_ptr<T>& lhs, const Shared_ptr<U>& rhs) noexcept {
	return lhs.get() == rhs.get();
}

template <typename T, typename U>
bool operator!=(const Shared_ptr<T>& lhs, const Shared_ptr<U>& rhs) noexcept {
	return lhs.get() != rhs.get();
}

template <typename T>
bool operator==(const Shared_ptr<T>& lhs, std::nullptr_t) noexcept {
	return !lhs;
}

template <typename T>
bool operator==(std::nullptr_t, const Shared_ptr<T>& lhs) noexcept {
	return !lhs;
}

template <typename T>
bool operator!=(const Shared_ptr<T>& lhs, std::nullptr_t) noexcept {
	return (bool)lhs;
}

template <typename T>
bool operator!=(std::nullptr_t, const Shared_ptr<T>& lhs) noexcept {
	return (bool)lhs;
}


// === Weak_ptr / Shared_ptr for [] ===

#if __cplusplus >= 201703L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201703L)
template <typename T>
class SMARTPTR_API Weak_ptr<T[]> {
	template <typename U>
	friend class Shared_ptr;

	Shared_ptr_storage<T>* control_block = nullptr;

public:
	constexpr Weak_ptr() noexcept = default;

	Weak_ptr(const Shared_ptr<T[]>& source_shared) noexcept : control_block(static_cast<Shared_ptr_storage<T>*>(source_shared.get_storage())) {
		if (control_block)
			control_block->add_weak();
	}

	Weak_ptr(const Weak_ptr& other) noexcept : control_block(other.control_block) {
		if (control_block)
			control_block->add_weak();
	}

	Weak_ptr(Weak_ptr&& other) noexcept : control_block(other.control_block) { other.control_block = nullptr; }


	~Weak_ptr() {
		if (control_block)
			control_block->release_weak();
	}


	_NODISCARD bool expired() const noexcept { return !control_block || control_block->shared_ref_count.load(std::memory_order_acquire) == 0; }

	_NODISCARD long use_count() const noexcept { return control_block ? control_block->shared_ref_count.load(std::memory_order_acquire) : 0; }

	_NODISCARD Shared_ptr<T[]> lock() const noexcept {
		if (control_block && control_block->try_add_shared()) {
			Shared_ptr<T[]> locked_ptr;
			locked_ptr.control_block = control_block;
			return locked_ptr;
		}
		return Shared_ptr<T[]>{};
	}

	void reset() noexcept {
		if (control_block)
			control_block->release_weak();
		control_block = nullptr;
	}

	void swap(Weak_ptr& other) noexcept { std::swap(control_block, other.control_block); }

	_NODISCARD void* get_storage() const noexcept { return control_block; }


	Weak_ptr& operator=(const Weak_ptr& other) noexcept {
		if (this != &other) {
			if (control_block)
				control_block->release_weak();
			control_block = other.control_block;
			if (control_block)
				control_block->add_weak();
		}
		return *this;
	}

	Weak_ptr& operator=(Weak_ptr&& other) noexcept {
		if (this != &other) {
			if (control_block)
				control_block->release_weak();
			control_block = other.control_block;
			other.control_block = nullptr;
		}
		return *this;
	}

	Weak_ptr& operator=(const Shared_ptr<T[]>& source_shared) noexcept {
		if (control_block)
			control_block->release_weak();
		control_block = static_cast<Shared_ptr_storage<T>*>(source_shared.get_storage());
		if (control_block)
			control_block->add_weak();
		return *this;
	}
};


// === Shared_ptr for [] ===

template <typename T>
class SMARTPTR_API Shared_ptr<T[]> {
	friend class Weak_ptr<T[]>;

	Shared_ptr_storage<T>* control_block = nullptr;

public:
	using element_type = T;


	constexpr Shared_ptr() noexcept = default;

	constexpr Shared_ptr(std::nullptr_t) noexcept : control_block(nullptr) { }

	explicit Shared_ptr(T* ptr) : control_block(nullptr) {
		if (ptr)
			control_block = new Shared_ptr_storage<T>(ptr, [](T* raw_ptr) { delete[] raw_ptr; });
	}

	template <typename Del, typename = std::enable_if_t<std::is_invocable_v<Del, T*>>>
	Shared_ptr(T* ptr, Del&& custom_deleter) : control_block(nullptr) {
		if (ptr)
			control_block = new Shared_ptr_storage<T>(ptr, std::forward<Del>(custom_deleter));
	}

	Shared_ptr(const Shared_ptr& other) noexcept : control_block(other.control_block) {
		if (control_block)
			control_block->add_shared();
	}

	Shared_ptr(Shared_ptr&& other) noexcept : control_block(other.control_block) { other.control_block = nullptr; }

	explicit Shared_ptr(const Weak_ptr<T[]>& source_weak) {
		Shared_ptr_storage<T>* weak_control_block = static_cast<Shared_ptr_storage<T>*>(source_weak.get_storage());
		if (!weak_control_block || !weak_control_block->try_add_shared())
			throw std::bad_weak_ptr{};
		control_block = weak_control_block;
	}


	~Shared_ptr() {
		if (control_block)
			control_block->release_shared();
	}


	_NODISCARD T* get() const noexcept { return control_block ? control_block->managed_resource : nullptr; }

	_NODISCARD long use_count() const noexcept { return control_block ? control_block->shared_ref_count.load(std::memory_order_acquire) : 0; }

	_NODISCARD bool unique() const noexcept { return use_count() == 1; }

	void* get_storage() const noexcept { return control_block; }

	void reset(T* ptr = nullptr) { Shared_ptr(ptr).swap(*this); }

	void swap(Shared_ptr& other) noexcept { std::swap(control_block, other.control_block); }


	Shared_ptr& operator=(const Shared_ptr& other) noexcept {
		if (this != &other) {
			Shared_ptr_storage<T>* previous_block = control_block;
			control_block = other.control_block;
			if (control_block)
				control_block->add_shared();
			if (previous_block)
				previous_block->release_shared();
		}
		return *this;
	}

	Shared_ptr& operator=(Shared_ptr&& other) noexcept {
		if (this != &other) {
			if (control_block)
				control_block->release_shared();
			control_block = other.control_block;
			other.control_block = nullptr;
		}
		return *this;
	}

	Shared_ptr& operator=(std::nullptr_t) noexcept {
		reset();
		return *this;
	}

	_NODISCARD explicit operator bool() const noexcept { return control_block != nullptr; }

	_NODISCARD T& operator[](size_t i) const noexcept {
		assert(get());
		return get()[i];
	}

	bool operator==(const Shared_ptr& other) const noexcept { return control_block == other.control_block; }

	bool operator!=(const Shared_ptr& other) const noexcept { return control_block != other.control_block; }
};
#endif


// === Global Factory functions ===

template <typename T, typename... Args>
_NODISCARD SMARTPTR_API std::enable_if_t<!std::is_array_v<T>, Shared_ptr<T>> make_shared(Args&&... args) {
	return Shared_ptr<T>(new T(std::forward<Args>(args)...));
}

#if __cplusplus >= 201703L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201703L)
template <typename T>
_NODISCARD SMARTPTR_API std::enable_if_t<std::is_array_v<T> && std::extent_v<T> == 0, Shared_ptr<T>> make_shared(size_t element_count) {
	using Extent = std::remove_extent_t<T>;
	return Shared_ptr<T>(new Extent[element_count]());
}
#endif

template <typename T, typename Alloc, typename... Args>
_NODISCARD SMARTPTR_API std::enable_if_t<!std::is_array_v<T>, Shared_ptr<T>> allocate_shared(Alloc alloc, Args&&... args) {
	using rebound_alloc_type = typename std::allocator_traits<Alloc>::template rebind_alloc<T>;
	using alloc_traits_type = std::allocator_traits<rebound_alloc_type>;
	rebound_alloc_type rebound_allocator{alloc};
	T* allocated_ptr = alloc_traits_type::allocate(rebound_allocator, 1);
	try {
		alloc_traits_type::construct(rebound_allocator, allocated_ptr, std::forward<Args>(args)...);
	}
	catch (...) {
		alloc_traits_type::deallocate(rebound_allocator, allocated_ptr, 1);
		throw;
	}
	try {
		return Shared_ptr<T>(allocated_ptr, [captured = rebound_allocator](T* raw_ptr) mutable {
			using Traits = std::allocator_traits<rebound_alloc_type>;
			Traits::destroy(captured, raw_ptr);
			Traits::deallocate(captured, raw_ptr, 1);
		});
	}
	catch (...) {
		alloc_traits_type::destroy(rebound_allocator, allocated_ptr);
		alloc_traits_type::deallocate(rebound_allocator, allocated_ptr, 1);
		throw;
	}
}


// === Free swap ===

template <typename T>
void swap(Shared_ptr<T>& first, Shared_ptr<T>& second) noexcept {
	first.swap(second);
}

template <typename T>
void swap(Weak_ptr<T>& first, Weak_ptr<T>& second) noexcept {
	first.swap(second);
}

template <typename T, typename D>
void swap(Unique_ptr<T, D>& first, Unique_ptr<T, D>& second) noexcept {
	first.swap(second);
}