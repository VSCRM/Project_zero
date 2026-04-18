#pragma once

#include "pch.h"
#include <algorithm>
#include <chrono>
#include <climits>
#include <functional>
#include <future>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <mutex>
#include <ratio>
#include <shared_mutex>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>


// === Fields ===

template <typename T>
class Fields {
protected:
	T* data_ptr = nullptr;
	std::vector<T> arr;
	size_t SIZE = 0;
	std::function<void()> sync_func = nullptr;

	mutable std::shared_mutex arr_mutex;
	static inline std::mutex cout_mutex;


	template <typename F>
	auto measure_time(const std::string& name, F func) -> decltype(func());

public:
	Fields(T* data, size_t s) : data_ptr(data), arr(data, data + s), SIZE(s) {
		sync_func = [this, data]() {
			if (data)
				std::copy(this->arr.begin(), this->arr.end(), data);
		};
	}

	template <typename C>
	Fields(C& data) : data_ptr(nullptr), arr(std::begin(data), std::end(data)), SIZE(arr.size()) {
		C* data_ptr_c = &data;
		sync_func = [this, data_ptr_c]() { data_ptr_c->assign(arr.begin(), arr.end()); };
	}

	Fields(std::vector<T>&& data) noexcept : data_ptr(nullptr), arr(std::move(data)), SIZE(arr.size()) { }


	virtual ~Fields() = default;


	template <typename I>
	_NODISCARD bool is_sorted(I first, I last) const {
		std::shared_lock lock(arr_mutex);
		return std::is_sorted(first, last);
	}

	T& get_elem(size_t i) {
		std::shared_lock lock(arr_mutex);
		return arr[i];
	}

	size_t size() const {
		std::shared_lock lock(arr_mutex);
		return arr.size();
	}

	void perform_sync() {
		std::unique_lock lock(arr_mutex);
		if (sync_func)
			sync_func();
	}

	auto begin() const { return arr.begin(); }

	auto end() const { return arr.end(); }

	auto begin() { return arr.begin(); }

	auto end() { return arr.end(); }
};


// === Search Algorithms ===

template <typename T>
class Linear_search : virtual public Fields<T> {
protected:
	_NODISCARD std::vector<size_t> find(const T& key);

	_NODISCARD std::future<std::vector<size_t>> find_async(const T& key) {
		return std::async(std::launch::async, [this, key]() { return find(key); });
	}

public:
	Linear_search(T* data, size_t s) : Fields<T>(data, s) { }

	template <typename C>
	Linear_search(C& data) : Fields<T>(data) { }
};

template <typename T>
class Binary_search : public virtual Fields<T> {
protected:
	_NODISCARD std::vector<size_t> find(const T& key);

	_NODISCARD std::future<std::vector<size_t>> find_async(const T& key) {
		return std::async(std::launch::async, [this, key]() { return find(key); });
	}

public:
	Binary_search(T* data, size_t s) : Fields<T>(data, s) { }

	template <typename C>
	Binary_search(C& data) : Fields<T>(data) { }
};


// === Sorting Algorithms ===

template <typename T>
class Selection_sort : virtual public Fields<T> {
protected:
	void sort();

	_NODISCARD std::future<void> sort_async() {
		return std::async(std::launch::async, [this]() { sort(); });
	}

public:
	Selection_sort(T* data, size_t s) : Fields<T>(data, s) { }

	template <typename C>
	Selection_sort(C& data) : Fields<T>(data) { }
};

template <typename T>
class Bubble_sort : virtual public Fields<T> {
protected:
	void sort();

	_NODISCARD std::future<void> sort_async() {
		return std::async(std::launch::async, [this]() { sort(); });
	}

public:
	Bubble_sort(T* data, size_t s) : Fields<T>(data, s) { }

	template <typename C>
	Bubble_sort(C& data) : Fields<T>(data) { }
};

template <typename T>
class Insertion_sort : virtual public Fields<T> {
protected:
	void sort();

	_NODISCARD std::future<void> sort_async() {
		return std::async(std::launch::async, [this]() { sort(); });
	}

public:
	Insertion_sort(T* data, size_t s) : Fields<T>(data, s) { }

	template <typename C>
	Insertion_sort(C& data) : Fields<T>(data) { }
};

template <typename T>
class Quick_sort : virtual public Fields<T> {
protected:
	using iterator = typename std::vector<T>::iterator;


	void sort(iterator left, iterator right);

	void sort();

	_NODISCARD std::future<void> sort_async() {
		return std::async(std::launch::async, [this]() { sort(); });
	}

public:
	Quick_sort(T* data, size_t s) : Fields<T>(data, s) { }

	template <typename C>
	Quick_sort(C& data) : Fields<T>(data) { }
};


// === Display

template <typename T>
class Search : public Linear_search<T>, public Binary_search<T> {
private:
	_NODISCARD bool input_key(T& key);

	void print_console_result(const std::vector<size_t>& match);

public:
	Search(T* data, size_t s) : Fields<T>(data, s), Linear_search<T>(data, s), Binary_search<T>(data, s) { }

	template <typename C>
	Search(C& data) : Fields<T>(data), Linear_search<T>(data), Binary_search<T>(data) { }


	void lsearch_console();

	void bsearch_console();

	void lsearch_console_async();

	void bsearch_console_async();
};

template <typename T>
class Sort : public Selection_sort<T>, public Bubble_sort<T>, public Insertion_sort<T>, public Quick_sort<T> {
public:
	Sort(T* data, size_t s) : Fields<T>(data, s), Selection_sort<T>(data, s), Bubble_sort<T>(data, s), Insertion_sort<T>(data, s), Quick_sort<T>(data, s) { }

	template <typename C>
	Sort(C& data) : Fields<T>(data), Selection_sort<T>(data), Bubble_sort<T>(data), Insertion_sort<T>(data), Quick_sort<T>(data) { }


	void ssort_console();

	void bsort_console();

	void isort_console();

	void qsort_console();

	_NODISCARD std::future<void> ssort_async();

	_NODISCARD std::future<void> bsort_async();

	_NODISCARD std::future<void> isort_async();

	_NODISCARD std::future<void> qsort_async();
};


// === Realization: Fields ===

template <typename T>
template <typename F>
auto Fields<T>::measure_time(const std::string& name, F func) -> decltype(func()) {
	auto start = std::chrono::high_resolution_clock::now();

	if constexpr (std::is_void_v<decltype(func())>) {
		func();

		auto end = std::chrono::high_resolution_clock::now();
		std::chrono::duration<double, std::micro> duration = end - start;

		std::lock_guard<std::mutex> lock(cout_mutex);
		std::cout << "[" << name << "] Time: " << duration.count() << " micros\n";
	}
	else {
		auto result = func();

		auto end = std::chrono::high_resolution_clock::now();
		std::chrono::duration<double, std::micro> duration = end - start;

		{
			std::lock_guard<std::mutex> lock(cout_mutex);
			std::cout << "[" << name << "] Time: " << duration.count() << " micros\n";
		}
		return result;
	}
}


// === Realization: Search ===

template <typename T>
std::vector<size_t> Linear_search<T>::find(const T& key) {
	std::shared_lock lock(this->arr_mutex);

	std::vector<size_t> match;
	size_t index = 0;

	for (auto i = this->begin(); i != this->end(); ++i, ++index) {
		if (key == *i)
			match.push_back(index);
	}
	return match;
}

template <typename T>
std::vector<size_t> Binary_search<T>::find(const T& key) {
	std::shared_lock lock(this->arr_mutex);

	if (this->arr.size() == 0)
		return {};
	if (!std::is_sorted(this->begin(), this->end()))
		throw std::runtime_error("Array must be sorted");

	auto range = std::equal_range(this->begin(), this->end(), key);

	std::vector<size_t> match(std::distance(range.first, range.second));
	size_t index = std::distance(this->begin(), range.first);

	for (size_t i = 0; i < match.size(); ++i)
		match[i] = index + i;

	return match;
}


// === Realization: Sortings ===

template <typename T>
void Selection_sort<T>::sort() {
	std::unique_lock lock(this->arr_mutex);

	for (auto i = this->begin(); i != this->end(); ++i) {
		auto min_i = std::min_element(i, this->end());
		if (i != min_i)
			std::iter_swap(i, min_i);
	}
}

template <typename T>
void Bubble_sort<T>::sort() {
	std::unique_lock lock(this->arr_mutex);

	if (this->arr.size() < 2)
		return;
	for (auto end_i = this->end(); end_i != this->begin(); --end_i)
		for (auto i = this->begin(); std::next(i) != end_i; ++i)
			if (*std::next(i) < *i)
				std::iter_swap(i, std::next(i));
}

template <typename T>
void Insertion_sort<T>::sort() {
	std::unique_lock lock(this->arr_mutex);

	if (this->arr.size() < 2)
		return;
	for (auto i = std::next(this->begin()); i != this->end(); ++i) {
		auto key = *i;
		auto j = i;
		while (j != this->begin() && *(std::prev(j)) > key) {
			*j = *(std::prev(j));
			--j;
		}
		*j = key;
	}
}

template <typename T>
void Quick_sort<T>::sort() {
	std::unique_lock lock(this->arr_mutex);

	if (this->arr.size() < 2)
		return;
	sort(this->begin(), std::prev(this->end()));
}

template <typename T>
void Quick_sort<T>::sort(iterator left, iterator right) {
	if (left >= right)
		return;

	auto middle = *std::next(left, std::distance(left, right) / 2);
	auto i = left;
	auto j = right;

	do {
		while (*i < middle)
			++i;
		while (j != left && *j > middle)
			--j;
		if (i <= j) {
			std::iter_swap(i, j);
			++i;
			if (j == left)
				break;
			--j;
		}
	} while (i <= j);
	if (i < right)
		sort(i, right);
	if (j > left)
		sort(left, j);
}


// === Realization: Display — Search

template <typename T>
bool Search<T>::input_key(T& key) {
	if (!(std::cin >> key)) {
		std::lock_guard<std::mutex> lock(this->cout_mutex);
		std::cout << "Invalid input. Try again.\n";
		std::cin.clear();
		std::cin.ignore(LLONG_MAX, '\n');
		return false;
	}
	return true;
}

template <typename T>
void Search<T>::print_console_result(const std::vector<size_t>& match) {
	std::lock_guard<std::mutex> lock(this->cout_mutex);
	if (!match.empty()) {
		std::cout << "Find! Elements found at index: ";
		for (size_t m : match)
			std::cout << m << " ";
		std::cout << "\n";
	}
	else {
		std::cout << "Not found.\n";
	}
}

template <typename T>
void Search<T>::lsearch_console() {
	T key;

	while (true) {
		{
			std::lock_guard<std::mutex> lock(this->cout_mutex);
			std::cout << "[Linear] Enter search key: ";
		}
		if (!input_key(key))
			continue;

		auto results = this->measure_time("Linear Search", [this, &key]() -> std::vector<size_t> { return Linear_search<T>::find(key); });

		print_console_result(results);
		break;
	}
}

template <typename T>
void Search<T>::bsearch_console() {
	T key;

	if (!this->is_sorted(this->begin(), this->end())) {
		std::lock_guard<std::mutex> lock(this->cout_mutex);
		std::cout << "Error: Array must be sorted for binary search!\n";
		return;
	}
	while (true) {
		{
			std::lock_guard<std::mutex> lock(this->cout_mutex);
			std::cout << "[Binary] Enter key: ";
		}

		if (!input_key(key))
			continue;

		auto results = this->measure_time("Binary Search", [this, &key]() -> std::vector<size_t> { return Binary_search<T>::find(key); });

		print_console_result(results);
		break;
	}
}

template <typename T>
void Search<T>::lsearch_console_async() {
	T key;

	while (true) {
		{
			std::lock_guard<std::mutex> lock(this->cout_mutex);
			std::cout << "[Linear Async] Enter search key: ";
		}
		if (!input_key(key))
			continue;

		auto future = Linear_search<T>::find_async(key);
		auto results = future.get();

		print_console_result(results);
		break;
	}
}

template <typename T>
void Search<T>::bsearch_console_async() {
	T key;

	if (!this->is_sorted(this->begin(), this->end())) {
		std::lock_guard<std::mutex> lock(this->cout_mutex);
		std::cout << "Error: Array must be sorted for binary search!\n";
		return;
	}
	while (true) {
		{
			std::lock_guard<std::mutex> lock(this->cout_mutex);
			std::cout << "[Binary Async] Enter key: ";
		}

		if (!input_key(key))
			continue;

		auto future = Binary_search<T>::find_async(key);
		auto results = future.get();

		print_console_result(results);
		break;
	}
}


// === Realization: Display — Sort ===

template <typename T>
void Sort<T>::ssort_console() {
	this->measure_time("Selection Sort", [this]() { this->Selection_sort<T>::sort(); });
	this->perform_sync();
}

template <typename T>
void Sort<T>::bsort_console() {
	this->measure_time("Bubble Sort", [this]() { this->Bubble_sort<T>::sort(); });
	this->perform_sync();
}

template <typename T>
void Sort<T>::isort_console() {
	this->measure_time("Insertion Sort", [this]() { this->Insertion_sort<T>::sort(); });
	this->perform_sync();
}

template <typename T>
void Sort<T>::qsort_console() {
	this->measure_time("Quick Sort", [this]() { this->Quick_sort<T>::sort(); });
	this->perform_sync();
}

template <typename T>
std::future<void> Sort<T>::ssort_async() {
	return std::async(std::launch::async, [this]() {
		this->Selection_sort<T>::sort();
		this->perform_sync();
	});
}

template <typename T>
std::future<void> Sort<T>::bsort_async() {
	return std::async(std::launch::async, [this]() {
		this->Bubble_sort<T>::sort();
		this->perform_sync();
	});
}

template <typename T>
std::future<void> Sort<T>::isort_async() {
	return std::async(std::launch::async, [this]() {
		this->Insertion_sort<T>::sort();
		this->perform_sync();
	});
}

template <typename T>
std::future<void> Sort<T>::qsort_async() {
	return std::async(std::launch::async, [this]() {
		this->Quick_sort<T>::sort();
		this->perform_sync();
	});
}