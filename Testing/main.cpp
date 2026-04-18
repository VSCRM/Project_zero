#include "ADT.h"
#include "Allocator.h"
#include "My_algorithms.h"
#include "Smart_ptr.h"
#include <atomic>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>


// === Tester_base ===

class Tester_base {
protected:
	static void print_header(const std::string& name) { std::cout << "\n" << std::string(40, '=') << "\n [" << name << "]\n" << std::string(40, '=') << "\n"; }

	static void print_sub(int n, const std::string& label) { std::cout << "\n" << std::string(n, '-') << " " << label << "\n"; }

	template <typename T>
	static void run_specific_sort(Sort<T>& sort, int index) {
		switch (index) {
		case 0:
			sort.bsort_console();
			break;
		case 1:
			sort.isort_console();
			break;
		case 2:
			sort.ssort_console();
			break;
		case 3:
			sort.qsort_console();
			break;
		default:
			std::cout << "Unknown sort index\n";
			break;
		}
	}


	static constexpr int SORT_METHODS = 4;
};


// === Array_tester ===

class Array_tester : public Tester_base {
private:
	void fill(int arr[], int size) {
		for (int i = 0; i < size; ++i)
			arr[i] = rand() % 100;
	}

	void show(const int arr[], int size) {
		for (int i = 0; i < size; ++i)
			std::cout << arr[i] << " ";
		std::cout << "\n";
	}

	void run_test(int size, int sort_idx) {
		int* arr = new int[size];
		fill(arr, size);

		std::cout << "Initial: ";
		show(arr, size);

		Sort<int> sort(arr, size);
		run_specific_sort(sort, sort_idx);

		std::cout << "Sorted:  ";
		show(arr, size);

		if (sort_idx == SORT_METHODS - 1) {
			print_sub(20, "Search");
			Search<int> search(arr, size);
			search.lsearch_console();
			search.bsearch_console();
		}

		delete[] arr;
	}

public:
	void run_all(int size) {
		print_header("Classic Array");
		for (int i = 0; i < SORT_METHODS; ++i) {
			print_sub(30, "Test #" + std::to_string(i + 1));
			run_test(size, i);
		}
	}
};


// === Sortable_tester ===

template <template <typename...> class Container, typename T>
class Sortable_tester : public Tester_base {
private:
	std::string container_display_name;


	void fill(Container<T>& data_container, size_t size) {
		data_container.clear();
		for (size_t i = 0; i < size; ++i)
			data_container.push_back(static_cast<T>(rand() % 100));
	}

	void show(const Container<T>& data_container) {
		for (const auto& element_value : data_container)
			std::cout << element_value << " ";
		std::cout << "\n";
	}

	void run_test(size_t size, int sort_idx) {
		Container<T> data_container;
		fill(data_container, size);

		std::cout << "Initial: ";
		show(data_container);

		Sort<T> sort(data_container);
		run_specific_sort(sort, sort_idx);

		std::cout << "Sorted:  ";
		show(data_container);

		if (sort_idx == SORT_METHODS - 1) {
			print_sub(20, "Search");
			Search<T> search(data_container);
			search.lsearch_console();
			search.bsearch_console();
		}
	}

public:
	explicit Sortable_tester(std::string container_name) : container_display_name(std::move(container_name)) { }

	void run_all(size_t size) {
		print_header(container_display_name);
		for (int i = 0; i < SORT_METHODS; ++i) {
			print_sub(30, "Test #" + std::to_string(i + 1));
			run_test(size, i);
		}
	}
};


// === Sequence_tester ===

template <template <typename...> class Container, typename T>
class Sequence_tester : public Tester_base {
private:
	std::string container_display_name;


	void fill(Container<T>& data_container, size_t size) {
		data_container.clear();
		for (size_t i = 0; i < size; ++i)
			data_container.push_back(static_cast<T>(rand() % 100));
	}

	void show(const Container<T>& data_container) {
		for (const auto& element_value : data_container)
			std::cout << element_value << " ";
		std::cout << "\n";
	}

	void run_test(size_t size, int sort_idx) {
		Container<T> data_container;
		fill(data_container, size);

		std::cout << "Initial: ";
		show(data_container);

		Sort<T> sort(data_container);
		run_specific_sort(sort, sort_idx);

		std::cout << "Sorted:  ";
		show(data_container);

		if (sort_idx == SORT_METHODS - 1) {
			print_sub(20, "Search");
			Search<T> search(data_container);
			search.lsearch_console();
			search.bsearch_console();
		}
	}

public:
	explicit Sequence_tester(std::string container_name) : container_display_name(std::move(container_name)) { }

	void run_all(size_t size) {
		print_header(container_display_name);
		for (int i = 0; i < SORT_METHODS; ++i) {
			print_sub(30, "Test #" + std::to_string(i + 1));
			run_test(size, i);
		}
	}
};


// === Tree_tester ===

template <typename T>
class Tree_tester : public Tester_base {
private:
	void show(const Binary_tree<T>& tree) {
		for (const auto& element_value : tree)
			std::cout << element_value << " ";
		std::cout << "\n";
	}

	void run_test(size_t size) {
		Binary_tree<T> tree;
		std::vector<T> random_values;
		for (size_t i = 0; i < size; ++i)
			random_values.push_back(static_cast<T>(rand() % 100));

		std::cout << "Inserting: ";
		for (const auto& element_value : random_values) {
			std::cout << element_value << " ";
			tree.insert(element_value);
		}
		std::cout << "\n";

		std::cout << "In-order (sorted): ";
		show(tree);
		std::cout << "Size: " << tree.size() << "\n";

		T search_val = random_values[static_cast<size_t>(rand()) % random_values.size()];
		auto it = tree.find(search_val);
		std::cout << "Find " << search_val << ": " << (it != tree.end() ? "Found" : "Not found") << "\n";

		if (it != tree.end()) {
			tree.erase(it);
			std::cout << "After erase " << search_val << ": ";
			show(tree);
		}

		std::cout << "Min: " << *tree.begin() << "\n";
	}

public:
	void run_all(size_t size) {
		print_header("Binary_tree<T> (Red-Black)");
		for (int i = 0; i < 2; ++i) {
			print_sub(30, "Test #" + std::to_string(i + 1));
			run_test(size);
		}
	}
};


// === Stack_tester ===

template <typename T>
class Stack_tester : public Tester_base {
private:
	void drain_show(Stack<T>& stack_instance) {
		std::cout << "Top -> Bottom: ";
		while (!stack_instance.empty()) {
			std::cout << stack_instance.top() << " ";
			stack_instance.pop();
		}
		std::cout << "\n";
	}

	void run_test(size_t size) {
		Stack<T> stack_instance;

		std::cout << "Pushing: ";
		for (size_t i = 0; i < size; ++i) {
			T random_value = static_cast<T>(rand() % 100);
			std::cout << random_value << " ";
			stack_instance.push(random_value);
		}
		std::cout << "\n";

		std::cout << "Size: " << stack_instance.size() << ", Top: " << stack_instance.top() << "\n";

		std::cout << "Popping 3: ";
		for (int i = 0; i < 3 && !stack_instance.empty(); ++i) {
			std::cout << stack_instance.top() << " ";
			stack_instance.pop();
		}
		std::cout << "\nRemaining size: " << stack_instance.size() << "\n";

		stack_instance.emplace(static_cast<T>(42));
		std::cout << "After emplace(42), top: " << stack_instance.top() << "\n";

		drain_show(stack_instance);
	}

public:
	void run_all(size_t size) {
		print_header("Stack<T>");
		for (int i = 0; i < 2; ++i) {
			print_sub(30, "Test #" + std::to_string(i + 1));
			run_test(size);
		}
	}
};


// === Queue_tester ===

template <typename T>
class Queue_tester : public Tester_base {
private:
	void drain_show(Queue<T>& queue_instance) {
		std::cout << "Front -> Back: ";
		while (!queue_instance.empty()) {
			std::cout << queue_instance.front() << " ";
			queue_instance.pop();
		}
		std::cout << "\n";
	}

	void run_test(size_t size) {
		Queue<T> queue_instance;

		std::cout << "Enqueueing: ";
		for (size_t i = 0; i < size; ++i) {
			T random_value = static_cast<T>(rand() % 100);
			std::cout << random_value << " ";
			queue_instance.push(random_value);
		}
		std::cout << "\n";

		std::cout << "Size: " << queue_instance.size() << ", Front: " << queue_instance.front() << ", Back: " << queue_instance.back() << "\n";

		std::cout << "Dequeuing 3: ";
		for (int i = 0; i < 3 && !queue_instance.empty(); ++i) {
			std::cout << queue_instance.front() << " ";
			queue_instance.pop();
		}
		std::cout << "\nRemaining size: " << queue_instance.size() << "\n";

		queue_instance.emplace(static_cast<T>(99));
		std::cout << "After emplace(99), back: " << queue_instance.back() << "\n";

		drain_show(queue_instance);
	}

public:
	void run_all(size_t size) {
		print_header("Queue<T>");
		for (int i = 0; i < 2; ++i) {
			print_sub(30, "Test #" + std::to_string(i + 1));
			run_test(size);
		}
	}
};


// === Map_tester ===

template <typename Key, typename Val>
class Map_tester : public Tester_base {
private:
	void show_map(const Map<Key, Val>& ordered_map) {
		for (const auto& map_entry : ordered_map)
			std::cout << "[" << map_entry.first << ":" << map_entry.second << "] ";
		std::cout << "\n";
	}

	void show_multimap(const Multimap<Key, Val>& ordered_multimap) {
		for (const auto& map_entry : ordered_multimap)
			std::cout << "[" << map_entry.first << ":" << map_entry.second << "] ";
		std::cout << "\n";
	}

	void run_map_test(size_t size) {
		Map<Key, Val> test_map;
		for (size_t i = 0; i < size; ++i)
			test_map.insert({static_cast<Key>(rand() % 50), static_cast<Val>(rand() % 100)});

		std::cout << "Map (sorted by key): ";
		show_map(test_map);
		std::cout << "Size: " << test_map.size() << "\n";

		Key search_key = static_cast<Key>(rand() % 50);
		std::cout << "Contains key " << search_key << ": " << (test_map.contains(search_key) ? "Yes" : "No") << "\n";

		test_map.erase(search_key);
		std::cout << "After erase key " << search_key << ", size: " << test_map.size() << "\n";
	}

	void run_multimap_test(size_t size) {
		Multimap<Key, Val> test_multimap;
		for (size_t i = 0; i < size; ++i)
			test_multimap.insert({static_cast<Key>(rand() % 10), static_cast<Val>(rand() % 100)});

		std::cout << "Multimap: ";
		show_multimap(test_multimap);
		std::cout << "Size: " << test_multimap.size() << "\n";

		Key search_key = static_cast<Key>(4);
		std::cout << "Count of key " << search_key << ": " << test_multimap.count(search_key) << "\n";

		test_multimap.erase(search_key);
		std::cout << "After erase all key " << search_key << ", size: " << test_multimap.size() << "\n";
	}

public:
	void run_all(size_t size) {
		print_header("Map / Multimap");
		print_sub(30, "Map");
		run_map_test(size);
		print_sub(30, "Multimap");
		run_multimap_test(size);
	}
};


// === Set_tester ===

template <typename Key>
class Set_tester : public Tester_base {
private:
	void run_set_test(size_t size) {
		Set<Key> test_set;
		for (size_t i = 0; i < size; ++i)
			test_set.insert(static_cast<Key>(rand() % 30));

		std::cout << "Set (unique, sorted): ";
		for (const auto& element_value : test_set)
			std::cout << element_value << " ";
		std::cout << "\nSize: " << test_set.size() << "\n";

		Key search_key = static_cast<Key>(rand() % 30);
		std::cout << "Contains " << search_key << ": " << (test_set.contains(search_key) ? "Yes" : "No") << "\n";

		test_set.erase(search_key);
		std::cout << "After erase " << search_key << ", size: " << test_set.size() << "\n";
	}

	void run_multiset_test(size_t size) {
		Multiset<Key> test_multiset;
		for (size_t i = 0; i < size; ++i)
			test_multiset.insert(static_cast<Key>(rand() % 10));

		std::cout << "Multiset: ";
		for (const auto& element_value : test_multiset)
			std::cout << element_value << " ";
		std::cout << "\nSize: " << test_multiset.size() << "\n";

		Key search_key = static_cast<Key>(5);
		std::cout << "Count of " << search_key << ": " << test_multiset.count(search_key) << "\n";

		test_multiset.erase(search_key);
		std::cout << "After erase all " << search_key << ", size: " << test_multiset.size() << "\n";
	}

public:
	void run_all(size_t size) {
		print_header("Set / Multiset");
		print_sub(30, "Set");
		run_set_test(size);
		print_sub(30, "Multiset");
		run_multiset_test(size);
	}
};


// === Unordered_map_tester ===

template <typename Key, typename Val>
class Unordered_map_tester : public Tester_base {
private:
	void run_umap_test(size_t size) {
		Unordered_map<Key, Val> test_unordered_map;
		for (size_t i = 0; i < size; ++i)
			test_unordered_map.insert({static_cast<Key>(rand() % 50), static_cast<Val>(rand() % 100)});

		std::cout << "Unordered_map: ";
		for (const auto& map_entry : test_unordered_map)
			std::cout << "[" << map_entry.first << ":" << map_entry.second << "] ";
		std::cout << "\nSize: " << test_unordered_map.size() << ", load_factor: " << test_unordered_map.load_factor() << "\n";

		Key search_key = static_cast<Key>(rand() % 50);
		std::cout << "Contains " << search_key << ": " << (test_unordered_map.contains(search_key) ? "Yes" : "No") << "\n";

		test_unordered_map.erase(search_key);
		std::cout << "After erase " << search_key << ", size: " << test_unordered_map.size() << "\n";
	}

	void run_umultimap_test(size_t size) {
		Unordered_multimap<Key, Val> test_unordered_multimap;
		for (size_t i = 0; i < size; ++i)
			test_unordered_multimap.insert({static_cast<Key>(rand() % 10), static_cast<Val>(rand() % 100)});

		std::cout << "Unordered_multimap: ";
		for (const auto& map_entry : test_unordered_multimap)
			std::cout << "[" << map_entry.first << ":" << map_entry.second << "] ";
		std::cout << "\nSize: " << test_unordered_multimap.size() << "\n";

		Key search_key = static_cast<Key>(3);
		std::cout << "Count of key " << search_key << ": " << test_unordered_multimap.count(search_key) << "\n";

		test_unordered_multimap.erase(search_key);
		std::cout << "After erase all key " << search_key << ", size: " << test_unordered_multimap.size() << "\n";
	}

public:
	void run_all(size_t size) {
		print_header("Unordered_map / Unordered_multimap");
		print_sub(30, "Unordered_map");
		run_umap_test(size);
		print_sub(30, "Unordered_multimap");
		run_umultimap_test(size);
	}
};


// === Unordered_set_tester ===

template <typename Key>
class Unordered_set_tester : public Tester_base {
private:
	void run_uset_test(size_t size) {
		Unordered_set<Key> test_unordered_set;
		for (size_t i = 0; i < size; ++i)
			test_unordered_set.insert(static_cast<Key>(rand() % 30));

		std::cout << "Unordered_set: ";
		for (const auto& element_value : test_unordered_set)
			std::cout << element_value << " ";
		std::cout << "\nSize: " << test_unordered_set.size() << ", load_factor: " << test_unordered_set.load_factor() << "\n";

		Key search_key = static_cast<Key>(rand() % 30);
		std::cout << "Contains " << search_key << ": " << (test_unordered_set.contains(search_key) ? "Yes" : "No") << "\n";

		test_unordered_set.erase(search_key);
		std::cout << "After erase " << search_key << ", size: " << test_unordered_set.size() << "\n";
	}

	void run_umultiset_test(size_t size) {
		Unordered_multiset<Key> test_unordered_multiset;
		for (size_t i = 0; i < size; ++i)
			test_unordered_multiset.insert(static_cast<Key>(rand() % 10));

		std::cout << "Unordered_multiset: ";
		for (const auto& element_value : test_unordered_multiset)
			std::cout << element_value << " ";
		std::cout << "\nSize: " << test_unordered_multiset.size() << "\n";

		Key search_key = static_cast<Key>(5);
		std::cout << "Count of " << search_key << ": " << test_unordered_multiset.count(search_key) << "\n";

		test_unordered_multiset.erase(search_key);
		std::cout << "After erase all " << search_key << ", size: " << test_unordered_multiset.size() << "\n";
	}

public:
	void run_all(size_t size) {
		print_header("Unordered_set / Unordered_multiset");
		print_sub(30, "Unordered_set");
		run_uset_test(size);
		print_sub(30, "Unordered_multiset");
		run_umultiset_test(size);
	}
};


// === Thread_safe_tester ===

template <typename Container>
class Thread_safe_tester : public Tester_base {
private:
	using T = typename Container::value_type;
	std::string container_display_name;


	void run_rw_concurrent(size_t writes_per_thread) {
		Thread_safe<Container> safe;

		std::vector<std::thread> writers;
		for (int thread_index = 0; thread_index < 4; ++thread_index) {
			writers.emplace_back([&safe, writes_per_thread]() {
				for (size_t i = 0; i < writes_per_thread; ++i) {
					safe.write([](Container& thread_container) { thread_container.push_back(static_cast<T>(rand() % 100)); });
				}
			});
		}
		for (auto& worker_thread : writers)
			worker_thread.join();

		std::cout << "4 writer threads x " << writes_per_thread << " pushes => size: " << safe.size() << "\n";

		std::vector<std::thread> readers;
		std::atomic<size_t> read_total{0};
		for (int thread_index = 0; thread_index < 4; ++thread_index) {
			readers.emplace_back([&safe, &read_total]() { safe.read([&read_total](const Container& thread_container) { read_total += thread_container.size(); }); });
		}
		for (auto& worker_thread : readers)
			worker_thread.join();

		std::cout << "4 reader threads read total accumulated size: " << read_total.load() << "\n";

		auto container_snapshot = safe.snapshot();
		size_t shown_count = 0;
		std::cout << "Snapshot first 5: ";
		for (const auto& element_value : container_snapshot) {
			if (shown_count++ >= 5)
				break;
			std::cout << element_value << " ";
		}
		std::cout << "\n";

		safe.clear();
		std::cout << "After clear, size: " << safe.size() << "\n";
	}

	void run_swap_test() {
		Thread_safe<Container> safe_container_a, safe_container_b;
		safe_container_a.write([](Container& thread_container) {
			thread_container.push_back(static_cast<T>(11));
			thread_container.push_back(static_cast<T>(22));
		});
		safe_container_b.write([](Container& thread_container) { thread_container.push_back(static_cast<T>(33)); });

		std::cout << "Before swap: sa.size=" << safe_container_a.size() << ", sb.size=" << safe_container_b.size() << "\n";
		safe_container_a.swap(safe_container_b);
		std::cout << "After swap:  sa.size=" << safe_container_a.size() << ", sb.size=" << safe_container_b.size() << "\n";
	}

public:
	explicit Thread_safe_tester(std::string container_name) : container_display_name(std::move(container_name)) { }

	void run_all(size_t writes_per_thread) {
		print_header("Thread_safe<" + container_display_name + ">");
		print_sub(30, "Concurrent read/write");
		run_rw_concurrent(writes_per_thread);
		print_sub(30, "Swap");
		run_swap_test();
	}
};


// === Concurrent_tester ===

class Concurrent_tester : public Tester_base {
private:
	void run_concurrent_map(size_t ops_per_thread) {
		Concurrent_unordered_map<int, int> concurrent_map;

		std::vector<std::thread> threads;
		for (int thread_index = 0; thread_index < 4; ++thread_index) {
			threads.emplace_back([&concurrent_map, ops_per_thread, thread_index]() {
				for (size_t i = 0; i < ops_per_thread; ++i) {
					int random_key = rand() % 20, random_value = rand() % 100;
					if ((i + thread_index) % 3 == 0)
						concurrent_map.insert(random_key, random_value);
					else if ((i + thread_index) % 3 == 1)
						concurrent_map.contains(random_key);
					else
						concurrent_map.erase(random_key);
				}
			});
		}
		for (auto& worker_thread : threads)
			worker_thread.join();

		std::cout << "Concurrent_unordered_map: 4 threads x " << ops_per_thread << " mixed ops => size: " << concurrent_map.size() << "\n";

		auto [is_found, found_value] = concurrent_map.find(5);
		std::cout << "find(5): " << (is_found ? "found, val=" + std::to_string(found_value) : "not found") << "\n";
	}

	void run_concurrent_multimap(size_t ops_per_thread) {
		Concurrent_unordered_multimap<int, int> concurrent_multimap;

		std::vector<std::thread> threads;
		for (int thread_index = 0; thread_index < 4; ++thread_index) {
			threads.emplace_back([&concurrent_multimap, ops_per_thread]() {
				for (size_t i = 0; i < ops_per_thread; ++i)
					concurrent_multimap.insert(rand() % 10, rand() % 100);
			});
		}
		for (auto& worker_thread : threads)
			worker_thread.join();

		std::cout << "Concurrent_unordered_multimap: size=" << concurrent_multimap.size() << ", count(3)=" << concurrent_multimap.count(3) << "\n";
	}

	void run_concurrent_set(size_t ops_per_thread) {
		Concurrent_unordered_set<int> concurrent_set;

		std::vector<std::thread> threads;
		for (int thread_index = 0; thread_index < 4; ++thread_index) {
			threads.emplace_back([&concurrent_set, ops_per_thread, thread_index]() {
				for (size_t i = 0; i < ops_per_thread; ++i) {
					int random_key = rand() % 50;
					if ((i + thread_index) % 2 == 0)
						concurrent_set.insert(random_key);
					else
						concurrent_set.contains(random_key);
				}
			});
		}
		for (auto& worker_thread : threads)
			worker_thread.join();

		std::cout << "Concurrent_unordered_set: size=" << concurrent_set.size() << ", contains(7)=" << (concurrent_set.contains(7) ? "Yes" : "No") << "\n";
	}

	void run_concurrent_multiset(size_t ops_per_thread) {
		Concurrent_unordered_multiset<int> concurrent_multiset;

		std::vector<std::thread> threads;
		for (int thread_index = 0; thread_index < 4; ++thread_index) {
			threads.emplace_back([&concurrent_multiset, ops_per_thread]() {
				for (size_t i = 0; i < ops_per_thread; ++i)
					concurrent_multiset.insert(rand() % 20);
			});
		}
		for (auto& worker_thread : threads)
			worker_thread.join();

		std::cout << "Concurrent_unordered_multiset: size=" << concurrent_multiset.size() << ", count(5)=" << concurrent_multiset.count(5) << "\n";
	}

public:
	void run_all(size_t ops_per_thread) {
		print_header("Concurrent containers");
		print_sub(30, "Concurrent_unordered_map");
		run_concurrent_map(ops_per_thread);
		print_sub(30, "Concurrent_unordered_multimap");
		run_concurrent_multimap(ops_per_thread);
		print_sub(30, "Concurrent_unordered_set");
		run_concurrent_set(ops_per_thread);
		print_sub(30, "Concurrent_unordered_multiset");
		run_concurrent_multiset(ops_per_thread);
	}
};


// === Allocator_tester ===

class Allocator_tester : public Tester_base {
private:
	static constexpr size_t STACK_BUF = 8192;


	template <typename Container>
	static void show_seq(const Container& seq_container) {
		for (const auto& element_value : seq_container)
			std::cout << element_value << " ";
		std::cout << "\n";
	}

	void run_pool(size_t size) {
		Pool_resource pool_res(64);
		Pool_allocator<int> pool_alloc(&pool_res);

		Forward_list<int, Pool_allocator<int>> pool_forward_list(pool_alloc);
		for (size_t i = 0; i < size; ++i)
			pool_forward_list.push_back(static_cast<int>(rand() % 100));

		std::cout << "Forward_list<int, Pool_allocator> size=" << pool_forward_list.size() << ", total_chunks=" << pool_res.total_chunks() << "\n";
		std::cout << "Elements: ";
		show_seq(pool_forward_list);

		List<int, Pool_allocator<int>> pool_list(pool_alloc);
		for (size_t i = 0; i < size; ++i)
			pool_list.push_back(static_cast<int>(rand() % 100));

		std::cout << "List<int, Pool_allocator> size=" << pool_list.size() << "\n";
		std::cout << "Elements: ";
		show_seq(pool_list);
	}

	void run_monotonic(size_t size) {
		Monotonic_resource mono_res(4096);
		Monotonic_allocator<int> mono_alloc(&mono_res);

		Vector<int, Monotonic_allocator<int>> mono_vector(mono_alloc);
		for (size_t i = 0; i < size; ++i)
			mono_vector.push_back(static_cast<int>(rand() % 100));

		std::cout << "Vector<int, Monotonic_allocator> size=" << mono_vector.size() << ", used=" << mono_res.total_used() << "B, cap=" << mono_res.total_capacity() << "B\n";
		std::cout << "Elements: ";
		show_seq(mono_vector);

		Forward_list<int, Monotonic_allocator<int>> mono_forward_list(mono_alloc);
		for (size_t i = 0; i < size; ++i)
			mono_forward_list.push_back(static_cast<int>(rand() % 100));
		std::cout << "Forward_list<int, Monotonic_allocator> size=" << mono_forward_list.size() << ", used=" << mono_res.total_used() << "B\n";
	}

	void run_stack_alloc(size_t size) {
		auto stack_res = std::make_unique<Stack_resource<STACK_BUF>>();
		Stack_allocator<int, STACK_BUF> stack_alloc(stack_res.get());

		Forward_list<int, Stack_allocator<int, STACK_BUF>> stack_forward_list(stack_alloc);
		for (size_t i = 0; i < size; ++i)
			stack_forward_list.push_back(static_cast<int>(rand() % 100));

		std::cout << "Forward_list<int, Stack_allocator<" << STACK_BUF << ">> size=" << stack_forward_list.size() << ", stack_used=" << stack_res->stack_used() << "/" << stack_res->stack_cap() << ", overflowed=" << (stack_res->overflowed() ? "Yes" : "No") << "\n";
		std::cout << "Elements: ";
		show_seq(stack_forward_list);

		auto second_stack_resource = std::make_unique<Stack_resource<STACK_BUF>>();
		Stack_allocator<int, STACK_BUF> second_stack_alloc(second_stack_resource.get());
		List<int, Stack_allocator<int, STACK_BUF>> stack_list(second_stack_alloc);
		for (size_t i = 0; i < size; ++i)
			stack_list.push_back(static_cast<int>(rand() % 100));
		std::cout << "List<int, Stack_allocator> size=" << stack_list.size() << ", stack_used=" << second_stack_resource->stack_used() << "B\n";
	}

	void run_segregated(size_t size) {
		Segregated_allocator<int> seg_alloc;

		Vector<int, Segregated_allocator<int>> seg_vector(seg_alloc);
		for (size_t i = 0; i < size; ++i)
			seg_vector.push_back(static_cast<int>(rand() % 100));

		std::cout << "Vector<int, Segregated_allocator> size=" << seg_vector.size() << "\n";
		std::cout << "Elements: ";
		show_seq(seg_vector);

		Forward_list<int, Segregated_allocator<int>> seg_forward_list(seg_alloc);
		for (size_t i = 0; i < size; ++i)
			seg_forward_list.push_back(static_cast<int>(rand() % 100));
		std::cout << "Forward_list<int, Segregated_allocator> size=" << seg_forward_list.size() << "\n";
	}

	void run_debug(size_t size) {
		Debug_allocator<int> debug_alloc;

		Forward_list<int, Debug_allocator<int>> debug_forward_list(debug_alloc);
		for (size_t i = 0; i < size; ++i)
			debug_forward_list.push_back(static_cast<int>(rand() % 100));

		auto alloc_snap = debug_forward_list.get_allocator();
		const auto& alloc_statistics = alloc_snap.stats();
		std::cout << "Forward_list<int, Debug_allocator> size=" << debug_forward_list.size() << "\n";
		std::cout << "  alloc_calls=" << alloc_statistics.alloc_calls << ", dealloc_calls=" << alloc_statistics.dealloc_calls << "\n";
		std::cout << "  bytes_alloc=" << alloc_statistics.bytes_alloc << ", bytes_dealloc=" << alloc_statistics.bytes_dealloc << "\n";
		std::cout << "  peak_bytes=" << alloc_statistics.peak_bytes << ", live_bytes=" << alloc_statistics.live_bytes() << "\n";
		std::cout << "  has_leaks=" << (alloc_statistics.has_leaks() ? "Yes (expected, container still alive)" : "No") << "\n";
		debug_forward_list.clear();
		std::cout << "  After clear: live_bytes=" << alloc_snap.stats().live_bytes() << ", has_leaks=" << (alloc_snap.stats().has_leaks() ? "Yes" : "No") << "\n";

		Debug_allocator<int, Pool_allocator<int>> debug_pool_alloc(Pool_allocator<int>{});
		Vector<int, Debug_allocator<int, Pool_allocator<int>>> debug_vector(debug_pool_alloc);
		for (size_t i = 0; i < size; ++i)
			debug_vector.push_back(static_cast<int>(rand() % 100));

		auto pool_alloc_snapshot = debug_vector.get_allocator();
		const auto& pool_alloc_statistics = pool_alloc_snapshot.stats();
		std::cout << "Vector<int, Debug_allocator<int, Pool_allocator<int>>> size=" << debug_vector.size() << "\n";
		std::cout << "  alloc_calls=" << pool_alloc_statistics.alloc_calls << ", peak_bytes=" << pool_alloc_statistics.peak_bytes << "\n";
	}

public:
	void run_all(size_t size) {
		print_header("Allocator tests");
		print_sub(30, "Pool_allocator");
		run_pool(size);
		print_sub(30, "Monotonic_allocator");
		run_monotonic(size);
		print_sub(30, "Stack_allocator");
		run_stack_alloc(size);
		print_sub(30, "Segregated_allocator");
		run_segregated(size);
		print_sub(30, "Debug_allocator");
		run_debug(size);
	}
};


// === Smart_ptr_tester ===

class Smart_ptr_tester : public Tester_base {
private:
	void test_unique_scalar() {
		print_sub(30, "Unique_ptr<T>");
		Unique_ptr<int> uptr = make_unique<int>(234);
		std::cout << "Value: " << *uptr << ", address: " << uptr.get() << "\n";

		int* released_raw_ptr = uptr.release();
		std::cout << "After release, null: " << (uptr.get() == nullptr ? "Yes" : "No") << "\n";
		delete released_raw_ptr;

		uptr.reset(new int(200));
		std::cout << "After reset(200), value: " << *uptr << "\n";
	}

	void test_unique_array() {
		print_sub(30, "Unique_ptr<T[]>");
		constexpr size_t N = 4;
		Unique_ptr<int[]> arr = make_unique<int[]>(N);
		for (size_t i = 0; i < N; ++i) {
			arr[i] = static_cast<int>(i * 10 + 5);
			std::cout << "  [" << i << "] = " << arr[i] << "\n";
		}
	}

	void test_shared() {
		print_sub(30, "Shared_ptr<T>");
		Shared_ptr<int> shared_ptr_owner = make_shared<int>(567);
		{
			Shared_ptr<int> shared_ptr_copy = shared_ptr_owner;
			std::cout << "use_count (shared scope): " << shared_ptr_owner.use_count() << "\n";
			std::cout << "sp1=" << *shared_ptr_owner << ", sp2=" << *shared_ptr_copy << "\n";
			std::cout << "same storage: " << (shared_ptr_owner.get_storage() == shared_ptr_copy.get_storage() ? "Yes" : "No") << "\n";
		}
		std::cout << "use_count (after inner scope): " << shared_ptr_owner.use_count() << "\n";
		shared_ptr_owner.reset(new int(240));
		std::cout << "After reset(240), value: " << *shared_ptr_owner << "\n";
	}

#if defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
	void test_shared_array() {
		print_sub(30, "Shared_ptr<T[]>");
		constexpr size_t N = 4;
		Shared_ptr<int[]> shared_arr = make_shared<int[]>(N);
		for (size_t i = 0; i < N; ++i) {
			shared_arr[i] = static_cast<int>(i + 5);
			std::cout << "  [" << i << "] = " << shared_arr[i] << "\n";
		}
		std::cout << "use_count: " << shared_arr.use_count() << "\n";
	}
#endif

	void test_weak() {
		print_sub(30, "Weak_ptr<T>");
		Shared_ptr<int> owning_shared_ptr = make_shared<int>(144);
		Weak_ptr<int> weak_observer = owning_shared_ptr;

		std::cout << "use_count: " << weak_observer.use_count() << ", expired: " << (weak_observer.expired() ? "Yes" : "No") << "\n";

		if (auto locked = weak_observer.lock())
			std::cout << "Lock value: " << *locked << "\n";

		owning_shared_ptr.reset();
		std::cout << "After sp.reset(), expired: " << (weak_observer.expired() ? "Yes" : "No") << "\n";

		if (auto locked = weak_observer.lock())
			std::cout << "Lock value: " << *locked << "\n";
		else
			std::cout << "Lock failed (object expired)\n";
	}

#if defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
	void test_weak_array() {
		print_sub(30, "Weak_ptr<T[]>");
		constexpr size_t N = 2;
		Shared_ptr<int[]> shared_arr = make_shared<int[]>(N);
		shared_arr[0] = 89;
		shared_arr[1] = 97;

		Weak_ptr<int[]> weak_array_observer = shared_arr;
		if (auto locked = weak_array_observer.lock()) {
			std::cout << "Array alive: ";
			for (size_t i = 0; i < N; ++i)
				std::cout << locked[i] << " ";
			std::cout << "\n";
		}
		shared_arr.reset();
		std::cout << "After shared_arr.reset(), expired: " << (weak_array_observer.expired() ? "Yes" : "No") << "\n";
	}
#endif

#if defined(_MSVC_LANG) && _MSVC_LANG < 201703L
	void test_auto_ptr() {
		print_sub(30, "Auto_ptr<T>");
		Auto_ptr<int> auto_ptr_source(new int(96));
		std::cout << "Created: " << *auto_ptr_source << "\n";

		Auto_ptr<int> auto_ptr_dest = auto_ptr_source;
		std::cout << "After copy to ap2, ap2=" << *auto_ptr_dest << "\n";
		std::cout << "ap1 null: " << (auto_ptr_source.get() == nullptr ? "Yes" : "No") << "\n";

		auto_ptr_dest.reset(new int(60));
		std::cout << "After ap2.reset(60): " << *auto_ptr_dest << "\n";
	}
#endif

public:
	void run_all() {
		print_header("Smart pointers");

#if defined(_MSVC_LANG) && _MSVC_LANG < 201703L
		test_auto_ptr();
#endif

		test_unique_scalar();
		test_unique_array();
		test_shared();

#if defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
		test_shared_array();
#endif

		test_weak();

#if defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
		test_weak_array();
#endif
	}
};


// === main ===

int main() {
	srand(static_cast<unsigned>(time(nullptr)));

	constexpr size_t SIZE = 10;
	constexpr size_t CONCURRENT_OPS = 30;
	constexpr size_t TS_WRITES = 15;

	Smart_ptr_tester{}.run_all();
	system("pause");

	Array_tester{}.run_all(static_cast<int>(SIZE));
	system("pause");

	Sortable_tester<Forward_list, int>{"Forward_list<int>"}.run_all(SIZE);
	Sortable_tester<List, int>{"List<int>"}.run_all(SIZE);
	system("pause");

	Sequence_tester<Deque, int>{"Deque<int>"}.run_all(SIZE);
	Sequence_tester<Vector, int>{"Vector<int>"}.run_all(SIZE);
	system("pause");

	Tree_tester<int>{}.run_all(SIZE);
	Stack_tester<int>{}.run_all(SIZE);
	Queue_tester<int>{}.run_all(SIZE);
	system("pause");

	Map_tester<int, int>{}.run_all(SIZE);
	Set_tester<int>{}.run_all(SIZE);
	system("pause");

	Unordered_map_tester<int, int>{}.run_all(SIZE);
	Unordered_set_tester<int>{}.run_all(SIZE);
	system("pause");

	Thread_safe_tester<Forward_list<int>>{"Forward_list<int>"}.run_all(TS_WRITES);
	Thread_safe_tester<List<int>>{"List<int>"}.run_all(TS_WRITES);
	Thread_safe_tester<Vector<int>>{"Vector<int>"}.run_all(TS_WRITES);
	Thread_safe_tester<Deque<int>>{"Deque<int>"}.run_all(TS_WRITES);
	system("pause");

	Concurrent_tester{}.run_all(CONCURRENT_OPS);
	system("pause");

	Allocator_tester{}.run_all(SIZE);
	system("pause");

	return 0;
}