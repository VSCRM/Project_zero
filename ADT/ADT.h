#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <exception>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>


#ifndef ADT_NODISCARD
#if defined(_MSC_VER)
#define ADT_NODISCARD [[nodiscard]]
#else
#define ADT_NODISCARD __attribute__((warn_unused_result))
#endif
#endif
#ifdef _NODISCARD
#undef _NODISCARD
#endif
#define _NODISCARD ADT_NODISCARD


// === Single-linked list ===

template <typename T, typename Alloc = std::allocator<T>>
class Forward_list {
private:
	struct Node {
		T data;
		Node* next;
	};


	using Node_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<Node>;
	using Node_alloc_traits = std::allocator_traits<Node_alloc>;


	Node_alloc node_alloc_;
	Node* head = nullptr;
	Node* tail = nullptr;
	size_t fw_size = 0;


	template <typename... Args>
	Node* make_node(Node* next_ptr, Args&&... args) {
		Node* allocated_node_ptr = Node_alloc_traits::allocate(node_alloc_, 1);
		try {
			Node_alloc_traits::construct(node_alloc_, &allocated_node_ptr->data, std::forward<Args>(args)...);
			allocated_node_ptr->next = next_ptr;
		}
		catch (...) {
			Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
			throw;
		}
		return allocated_node_ptr;
	}

	void destroy_node(Node* allocated_node_ptr) noexcept {
		Node_alloc_traits::destroy(node_alloc_, &allocated_node_ptr->data);
		Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
	}

	void copy(const Forward_list& other) {
		clear();
		if (other.head == nullptr)
			return;

		try {
			head = make_node(nullptr, other.head->data);
			Node* current = head;
			Node* other_current = other.head;

			while (other_current->next != nullptr) {
				current->next = make_node(nullptr, other_current->next->data);
				current = current->next;
				other_current = other_current->next;
			}
			tail = current;
			fw_size = other.fw_size;
		}
		catch (...) {
			clear();
			throw;
		}
	}

	void move(Forward_list&& other) noexcept {
		head = other.head;
		tail = other.tail;
		fw_size = other.fw_size;

		other.head = nullptr;
		other.tail = nullptr;
		other.fw_size = 0;
	}

public:
	template <bool is_const>
	class Base_iterator {
		Node* curr_node;
		bool is_before_begin = false;
		friend class Forward_list<T, Alloc>;

	public:
		using iterator_category = std::forward_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = std::conditional_t<is_const, const T*, T*>;
		using reference = std::conditional_t<is_const, const T&, T&>;


		constexpr Base_iterator() : curr_node(nullptr), is_before_begin(false) { }

		constexpr Base_iterator(Node* node, bool is_before = false) : curr_node(node), is_before_begin(is_before) { }

		template <bool other_const>
		constexpr Base_iterator(const Base_iterator<other_const>& other) noexcept : curr_node(other.curr_node), is_before_begin(other.is_before_begin) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD Node* get_node() const { return curr_node; }


		constexpr _NODISCARD bool operator!=(const Base_iterator& other) const { return curr_node != other.curr_node; }

		constexpr _NODISCARD bool operator==(const Base_iterator& other) const { return curr_node == other.curr_node; }

		constexpr Base_iterator& operator++() {
			if (is_before_begin) {
				is_before_begin = false;
				return *this;
			}
			if (curr_node)
				curr_node = curr_node->next;
			return *this;
		}

		constexpr _NODISCARD reference operator*() const {
			if (is_before_begin)
				throw std::runtime_error("Cannot dereference before_begin");
			return curr_node->data;
		}

		constexpr _NODISCARD pointer operator->() const { return &curr_node->data; }
	};


	using value_type = T;
	using allocator_type = Alloc;
	using iterator = Base_iterator<false>;
	using const_iterator = Base_iterator<true>;


	constexpr Forward_list() noexcept : node_alloc_(), head(nullptr), tail(nullptr), fw_size(0) { }

	explicit Forward_list(const Alloc& alloc) noexcept : node_alloc_(alloc), head(nullptr), tail(nullptr), fw_size(0) { }

	Forward_list(const Forward_list& other) : node_alloc_(Node_alloc_traits::select_on_container_copy_construction(other.node_alloc_)), head(nullptr), tail(nullptr), fw_size(0) { copy(other); }

	Forward_list(const Forward_list& other, const Alloc& alloc) : node_alloc_(alloc), head(nullptr), tail(nullptr), fw_size(0) { copy(other); }

	constexpr Forward_list(Forward_list&& other) noexcept : node_alloc_(std::move(other.node_alloc_)), head(nullptr), tail(nullptr), fw_size(0) { move(std::move(other)); }

	Forward_list(Forward_list&& other, const Alloc& alloc) : node_alloc_(alloc), head(nullptr), tail(nullptr), fw_size(0) {
		if (node_alloc_ == other.node_alloc_)
			move(std::move(other));
		else
			copy(other);
	}

	Forward_list(std::initializer_list<T> list, const Alloc& alloc = Alloc()) : node_alloc_(alloc), head(nullptr), tail(nullptr), fw_size(0) {
		for (const auto& item : list)
			push_back(item);
	}


	~Forward_list() { clear(); }


	void push_back(const T& value) {
		if (head == nullptr) {
			head = make_node(nullptr, value);
			tail = head;
		}
		else {
			tail->next = make_node(nullptr, value);
			tail = tail->next;
		}
		++fw_size;
	}

	void push_back(T&& value) {
		if (head == nullptr) {
			head = make_node(nullptr, std::move(value));
			tail = head;
		}
		else {
			tail->next = make_node(nullptr, std::move(value));
			tail = tail->next;
		}
		++fw_size;
	}

	void push_front(const T& value) {
		head = make_node(head, value);

		if (tail == nullptr) {
			tail = head;
		}
		++fw_size;
	}

	void push_front(T&& value) {
		head = make_node(head, std::move(value));

		if (tail == nullptr) {
			tail = head;
		}
		++fw_size;
	}

	void pop_back() {
		if (head == nullptr)
			return;
		else if (head->next == nullptr) {
			destroy_node(head);
			head = nullptr;
			tail = nullptr;
		}
		else {
			Node* previous = head;
			Node* current = head->next;

			while (current->next != nullptr) {
				previous = current;
				current = current->next;
			}
			destroy_node(current);
			previous->next = nullptr;
			tail = previous;
		}
		--fw_size;
	}

	void pop_front() {
		if (head == nullptr)
			return;
		else if (head->next == nullptr) {
			destroy_node(head);
			head = nullptr;
			tail = nullptr;
		}
		else {
			Node* temp = head;
			head = head->next;
			destroy_node(temp);
		}
		--fw_size;
	}

	void erase_after(const_iterator iter) {
		Node* target_next = nullptr;
		if (iter.is_before_begin) {
			if (!head)
				return;
			target_next = head->next;
			destroy_node(head);
			head = target_next;
			if (!head)
				tail = nullptr;
			--fw_size;
			return;
		}
		if (!iter.curr_node || !iter.curr_node->next)
			return;

		Node* to_delete = iter.curr_node->next;
		iter.curr_node->next = to_delete->next;

		if (to_delete == tail)
			tail = iter.curr_node;

		destroy_node(to_delete);
		--fw_size;
	}

	void remove(const T& value) {
		Node* previous = nullptr;
		Node* current = head;

		while (current != nullptr) {
			if (current->data == value) {
				if (previous == nullptr) {
					head = head->next;

					if (head == nullptr)
						tail = nullptr;
					destroy_node(current);
					current = head;
				}
				else {
					previous->next = current->next;

					if (current == tail)
						tail = previous;
					destroy_node(current);
					current = previous->next;
				}
				--fw_size;
			}
			else {
				previous = current;
				current = current->next;
			}
		}
	}

	void clear() {
		while (head != nullptr) {
			Node* current = head;
			head = head->next;
			destroy_node(current);
		}
		tail = nullptr;
		fw_size = 0;
	}

	_NODISCARD bool find(const T& value) const {
		if (head == nullptr)
			return false;

		Node* current = head;

		while (current != nullptr) {
			if (current->data == value)
				return true;
			current = current->next;
		}
		return false;
	}

	constexpr _NODISCARD bool empty() const noexcept { return head == nullptr; }

	constexpr _NODISCARD size_t size() const noexcept { return fw_size; }

	_NODISCARD T& front() {
		if (empty())
			throw std::runtime_error("Forward_list is empty");
		return head->data;
	}

	_NODISCARD const T& front() const {
		if (empty())
			throw std::runtime_error("Forward_list is empty");
		return head->data;
	}

	template <typename input_it>
	void assign(input_it first, input_it last) {
		clear();
		for (; first != last; ++first)
			push_back(*first);
	}

	void swap(Forward_list& other) noexcept {
		Node* temp = head;
		head = other.head;
		other.head = temp;

		temp = tail;
		tail = other.tail;
		other.tail = temp;

		std::swap(this->fw_size, other.fw_size);
	}

	template <typename... Args>
	void emplace_front(Args&&... args) {
		head = make_node(head, std::forward<Args>(args)...);
		if (tail == nullptr)
			tail = head;
		++fw_size;
	}

	template <typename... Args>
	void emplace_back(Args&&... args) {
		Node* new_node = make_node(nullptr, std::forward<Args>(args)...);
		if (tail == nullptr) {
			head = new_node;
			tail = new_node;
		}
		else {
			tail->next = new_node;
			tail = new_node;
		}
		++fw_size;
	}

	template <typename... Args>
	iterator emplace_after(const_iterator pos, Args&&... args) {
		if (pos.is_before_begin) {
			emplace_front(std::forward<Args>(args)...);
			return iterator(head);
		}
		if (pos.curr_node == nullptr)
			return end();

		Node* new_node = make_node(pos.curr_node->next, std::forward<Args>(args)...);
		pos.curr_node->next = new_node;

		if (pos.curr_node == tail)
			tail = new_node;

		++fw_size;
		return iterator(new_node);
	}

	void insert_after(const_iterator iter, const T& value) { emplace_after(iter, value); }

	void insert_after(const_iterator iter, T&& value) { emplace_after(iter, std::move(value)); }

	Alloc get_allocator() const noexcept { return Alloc(node_alloc_); }


	Forward_list& operator=(const Forward_list& other) {
		if (this != &other) {
			if (Node_alloc_traits::propagate_on_container_copy_assignment::value)
				node_alloc_ = other.node_alloc_;
			clear();
			copy(other);
		}
		return *this;
	}

	Forward_list& operator=(Forward_list&& other) noexcept {
		if (this != &other) {
			clear();
			if (Node_alloc_traits::propagate_on_container_move_assignment::value)
				node_alloc_ = std::move(other.node_alloc_);
			move(std::move(other));
		}
		return *this;
	}


	constexpr _NODISCARD iterator begin() noexcept { return iterator(head); }

	constexpr _NODISCARD iterator end() noexcept { return iterator(nullptr); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return const_iterator(head); }

	constexpr _NODISCARD const_iterator end() const noexcept { return const_iterator(nullptr); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return const_iterator(head); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return const_iterator(nullptr); }

	constexpr _NODISCARD iterator before_begin() noexcept {
		iterator it(head);
		it.is_before_begin = true;
		return it;
	}

	constexpr _NODISCARD const_iterator before_begin() const noexcept {
		const_iterator it(head);
		it.is_before_begin = true;
		return it;
	}

	constexpr _NODISCARD const_iterator cbefore_begin() const noexcept {
		const_iterator it(head);
		it.is_before_begin = true;
		return it;
	}
};

template <typename T, typename Alloc>
void swap(Forward_list<T, Alloc>& first, Forward_list<T, Alloc>& second) noexcept {
	first.swap(second);
}


// === Double-linked list ===

template <typename T, typename Alloc = std::allocator<T>>
class List {
private:
	struct Node {
		T data;
		Node* previous;
		Node* next;


		template <typename... Args>
		constexpr Node(Node* prev, Node* next_iterator, Args&&... args) : data(std::forward<Args>(args)...), previous(prev), next(next_iterator) { }
	};


	using Node_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<Node>;
	using Node_alloc_traits = std::allocator_traits<Node_alloc>;


	Node_alloc node_alloc_;
	Node* head = nullptr;
	Node* tail = nullptr;
	size_t l_size = 0;


	template <typename... Args>
	Node* make_node(Node* prev, Node* next_ptr, Args&&... args) {
		Node* allocated_node_ptr = Node_alloc_traits::allocate(node_alloc_, 1);
		try {
			Node_alloc_traits::construct(node_alloc_, allocated_node_ptr, prev, next_ptr, std::forward<Args>(args)...);
		}
		catch (...) {
			Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
			throw;
		}
		return allocated_node_ptr;
	}

	void destroy_node(Node* allocated_node_ptr) noexcept {
		Node_alloc_traits::destroy(node_alloc_, allocated_node_ptr);
		Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
	}

	void copy(const List& other) {
		clear();
		if (other.l_size == 0)
			return;

		try {
			head = make_node(nullptr, nullptr, other.head->data);
			Node* current = head;
			Node* other_current = other.head->next;

			while (other_current != nullptr) {
				current->next = make_node(current, nullptr, other_current->data);
				current = current->next;
				other_current = other_current->next;
			}
			tail = current;
			l_size = other.l_size;
		}
		catch (...) {
			clear();
			throw;
		}
	}

	void move(List&& other) noexcept {
		head = other.head;
		tail = other.tail;
		l_size = other.l_size;

		other.head = nullptr;
		other.tail = nullptr;
		other.l_size = 0;
	}

	void pop_head() {
		if (!head)
			return;

		Node* temp = head;
		head = head->next;

		if (head != nullptr)
			head->previous = nullptr;
		else
			tail = nullptr;
		destroy_node(temp);
	}

	void pop_tail() {
		if (!tail)
			return;

		Node* temp = tail;
		tail = tail->previous;

		if (tail != nullptr)
			tail->next = nullptr;
		else
			head = nullptr;
		destroy_node(temp);
	}

public:
	template <bool is_const>
	class Base_iterator {
		Node* curr_node;
		Node* tail_ptr;
		friend class List<T, Alloc>;

	public:
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = std::conditional_t<is_const, const T*, T*>;
		using reference = std::conditional_t<is_const, const T&, T&>;


		constexpr Base_iterator() : curr_node(nullptr), tail_ptr(nullptr) { }

		constexpr Base_iterator(Node* node, Node* tail = nullptr) : curr_node(node), tail_ptr(tail) { }

		template <bool other_const>
		constexpr Base_iterator(const Base_iterator<other_const>& other) noexcept : curr_node(other.curr_node), tail_ptr(other.tail_ptr) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD Node* get_node() const { return curr_node; }


		constexpr _NODISCARD bool operator!=(const Base_iterator& other) const { return curr_node != other.curr_node; }

		constexpr _NODISCARD bool operator==(const Base_iterator& other) const { return curr_node == other.curr_node; }

		constexpr Base_iterator& operator++() {
			if (curr_node)
				curr_node = curr_node->next;
			return *this;
		}

		constexpr Base_iterator operator++(int) {
			Base_iterator temp = *this;
			++(*this);
			return temp;
		}

		constexpr Base_iterator& operator--() {
			if (curr_node == nullptr)
				curr_node = tail_ptr;
			else
				curr_node = curr_node->previous;
			return *this;
		}

		constexpr Base_iterator operator--(int) {
			Base_iterator temp = *this;
			--(*this);
			return temp;
		}

		constexpr _NODISCARD reference operator*() const { return curr_node->data; }

		constexpr _NODISCARD pointer operator->() const { return &curr_node->data; }
	};

	template <bool is_const>
	class Reverse_iterator {
		Node* curr_node;
		Node* tail_ptr;
		friend class List<T, Alloc>;

	public:
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = std::conditional_t<is_const, const T*, T*>;
		using reference = std::conditional_t<is_const, const T&, T&>;


		constexpr Reverse_iterator() : curr_node(nullptr), tail_ptr(nullptr) { }

		constexpr Reverse_iterator(Node* node, Node* tail = nullptr) : curr_node(node), tail_ptr(tail) { }

		template <bool other_const>
		constexpr Reverse_iterator(const Reverse_iterator<other_const>& other) noexcept : curr_node(other.curr_node), tail_ptr(other.tail_ptr) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD Node* get_node() const { return curr_node; }


		constexpr _NODISCARD bool operator!=(const Reverse_iterator& other) const { return curr_node != other.curr_node; }

		constexpr _NODISCARD bool operator==(const Reverse_iterator& other) const { return curr_node == other.curr_node; }

		constexpr Reverse_iterator& operator++() {
			if (curr_node == nullptr)
				curr_node = tail_ptr;
			else
				curr_node = curr_node->previous;
			return *this;
		}

		constexpr Reverse_iterator operator++(int) {
			Reverse_iterator temp = *this;
			++(*this);
			return temp;
		}

		constexpr Reverse_iterator& operator--() {
			if (curr_node == nullptr)
				curr_node = tail_ptr;
			else
				curr_node = curr_node->next;
			return *this;
		}

		constexpr Reverse_iterator operator--(int) {
			Reverse_iterator temp = *this;
			--(*this);
			return temp;
		}

		constexpr _NODISCARD reference operator*() const { return curr_node->data; }

		constexpr _NODISCARD pointer operator->() const { return &curr_node->data; }
	};


	using value_type = T;
	using allocator_type = Alloc;
	using iterator = Base_iterator<false>;
	using const_iterator = Base_iterator<true>;
	using reverse_iterator = Reverse_iterator<false>;
	using const_reverse_iterator = Reverse_iterator<true>;


	constexpr List() : node_alloc_(), head(nullptr), tail(nullptr), l_size(0) { }

	explicit List(const Alloc& alloc) : node_alloc_(alloc), head(nullptr), tail(nullptr), l_size(0) { }

	List(const List& other) : node_alloc_(Node_alloc_traits::select_on_container_copy_construction(other.node_alloc_)), head(nullptr), tail(nullptr), l_size(0) {
		if (other.l_size != 0)
			copy(other);
	}

	List(const List& other, const Alloc& alloc) : node_alloc_(alloc), head(nullptr), tail(nullptr), l_size(0) {
		if (other.l_size != 0)
			copy(other);
	}

	constexpr List(List&& other) noexcept : node_alloc_(std::move(other.node_alloc_)), head(nullptr), tail(nullptr), l_size(0) { move(std::move(other)); }

	List(List&& other, const Alloc& alloc) : node_alloc_(alloc), head(nullptr), tail(nullptr), l_size(0) {
		if (node_alloc_ == other.node_alloc_)
			move(std::move(other));
		else
			copy(other);
	}

	List(std::initializer_list<T> list, const Alloc& alloc = Alloc()) : node_alloc_(alloc), head(nullptr), tail(nullptr), l_size(0) {
		for (const auto& item : list)
			push_back(item);
	}


	~List() { clear(); }


	void push_back(const T& value) {
		if (l_size == 0) {
			head = make_node(nullptr, nullptr, value);
			tail = head;
		}
		else {
			tail->next = make_node(tail, nullptr, value);
			tail = tail->next;
		}
		++l_size;
	}

	void push_back(T&& value) {
		if (l_size == 0) {
			head = make_node(nullptr, nullptr, std::move(value));
			tail = head;
		}
		else {
			tail->next = make_node(tail, nullptr, std::move(value));
			tail = tail->next;
		}
		++l_size;
	}

	void push_front(const T& value) {
		if (l_size == 0) {
			head = make_node(nullptr, nullptr, value);
			tail = head;
		}
		else {
			Node* new_node = make_node(nullptr, head, value);
			head->previous = new_node;
			head = new_node;
		}
		++l_size;
	}

	void push_front(T&& value) {
		if (l_size == 0) {
			head = make_node(nullptr, nullptr, std::move(value));
			tail = head;
		}
		else {
			Node* new_node = make_node(nullptr, head, std::move(value));
			head->previous = new_node;
			head = new_node;
		}
		++l_size;
	}

	void pop_back() {
		if (l_size == 0)
			return;
		if (l_size == 1) {
			destroy_node(tail);
			head = nullptr;
			tail = nullptr;
		}
		else
			pop_tail();
		--l_size;
	}

	void pop_front() {
		if (l_size == 0)
			return;
		if (l_size == 1) {
			destroy_node(head);
			head = nullptr;
			tail = nullptr;
		}
		else
			pop_head();
		--l_size;
	}

	void remove(const T& value) {
		Node* current = head;

		while (current != nullptr) {
			if (current->data == value) {
				Node* to_delete = current;
				current = current->next;

				if (to_delete == head) {
					head = to_delete->next;
					if (head)
						head->previous = nullptr;
					else
						tail = nullptr;
				}
				else if (to_delete == tail) {
					tail = to_delete->previous;
					if (tail)
						tail->next = nullptr;
					else
						head = nullptr;
				}
				else {
					to_delete->previous->next = to_delete->next;
					to_delete->next->previous = to_delete->previous;
				}
				destroy_node(to_delete);
				--l_size;
			}
			else
				current = current->next;
		}
	}

	void clear() {
		while (head != nullptr) {
			Node* temp = head;
			head = head->next;
			destroy_node(temp);
		}
		tail = nullptr;
		l_size = 0;
	}

	_NODISCARD bool find(const T& value) const {
		Node* current = head;

		while (current != nullptr) {
			if (current->data == value)
				return true;
			current = current->next;
		}
		return false;
	}

	void reverse() {
		if (!head)
			return;

		Node* current = head;
		Node* temp = nullptr;

		while (current) {
			temp = current->previous;
			current->previous = current->next;
			current->next = temp;
			current = current->previous;
		}
		std::swap(head, tail);
	}

	_NODISCARD iterator insert(const_iterator pos, const T& value) {
		Node* curr = pos.curr_node;

		if (curr == nullptr) {
			push_back(value);
			return iterator(tail);
		}
		if (curr == head) {
			push_front(value);
			return iterator(head);
		}

		Node* new_node = make_node(curr->previous, curr, value);
		curr->previous->next = new_node;
		curr->previous = new_node;

		++l_size;
		return iterator(new_node);
	}

	_NODISCARD iterator erase(const_iterator pos) {
		Node* to_delete = pos.curr_node;

		if (to_delete == nullptr)
			return end();

		Node* next_node = to_delete->next;

		if (to_delete == head) {
			pop_front();
		}
		else if (to_delete == tail) {
			pop_back();
			next_node = nullptr;
		}
		else {
			to_delete->previous->next = to_delete->next;
			to_delete->next->previous = to_delete->previous;
			destroy_node(to_delete);
			--l_size;
		}
		return iterator(next_node, tail);
	}

	template <typename... Args>
	_NODISCARD iterator emplace(const_iterator pos, Args&&... args) {
		Node* curr = pos.curr_node;

		if (curr == head) {
			Node* new_node = make_node(nullptr, head, std::forward<Args>(args)...);

			if (head)
				head->previous = new_node;
			head = new_node;
			if (!tail)
				tail = head;

			++l_size;
			return iterator(head);
		}
		if (curr == nullptr) {
			emplace_back(std::forward<Args>(args)...);
			return iterator(tail);
		}

		Node* new_node = make_node(curr->previous, curr, std::forward<Args>(args)...);
		curr->previous->next = new_node;
		curr->previous = new_node;
		++l_size;
		return iterator(new_node);
	}

	void splice(const_iterator pos, List& other) {
		if (other.empty() || this == &other)
			return;

		Node* curr = pos.curr_node;
		Node* other_first = other.head;
		Node* other_last = other.tail;

		other.head = other.tail = nullptr;
		l_size += other.l_size;
		other.l_size = 0;

		if (curr == head) {
			other_last->next = head;
			if (head)
				head->previous = other_last;
			head = other_first;
			if (!tail)
				tail = other_last;
		}
		else if (curr == nullptr) {
			if (!head) {
				head = other_first;
				tail = other_last;
			}
			else {
				tail->next = other_first;
				other_first->previous = tail;
				tail = other_last;
			}
		}
		else {
			Node* prev_node = curr->previous;

			prev_node->next = other_first;
			other_first->previous = prev_node;

			other_last->next = curr;
			curr->previous = other_last;
		}
	}

	constexpr _NODISCARD bool empty() const noexcept { return head == nullptr; }

	constexpr _NODISCARD size_t size() const noexcept { return l_size; }

	_NODISCARD T& back() {
		if (empty())
			throw std::runtime_error("List is empty");
		return tail->data;
	}

	_NODISCARD const T& back() const {
		if (empty())
			throw std::runtime_error("List is empty");
		return tail->data;
	}

	_NODISCARD T& front() {
		if (empty())
			throw std::runtime_error("List is empty");
		return head->data;
	}

	_NODISCARD const T& front() const {
		if (empty())
			throw std::runtime_error("List is empty");
		return head->data;
	}

	template <typename input_it>
	void assign(input_it first, input_it last) {
		clear();
		for (; first != last; ++first)
			push_back(*first);
	}

	void swap(List& other) noexcept {
		if (Node_alloc_traits::propagate_on_container_swap::value)
			std::swap(node_alloc_, other.node_alloc_);
		std::swap(head, other.head);
		std::swap(tail, other.tail);
		std::swap(l_size, other.l_size);
	}

	template <typename... Args>
	void emplace_front(Args&&... args) {
		if (l_size == 0) {
			head = make_node(nullptr, nullptr, std::forward<Args>(args)...);
			tail = head;
		}
		else {
			Node* new_node = make_node(nullptr, head, std::forward<Args>(args)...);
			head->previous = new_node;
			head = new_node;
		}
		++l_size;
	}

	template <typename... Args>
	void emplace_back(Args&&... args) {
		if (l_size == 0) {
			head = make_node(nullptr, nullptr, std::forward<Args>(args)...);
			tail = head;
		}
		else {
			tail->next = make_node(tail, nullptr, std::forward<Args>(args)...);
			tail = tail->next;
		}
		++l_size;
	}

	Alloc get_allocator() const noexcept { return Alloc(node_alloc_); }


	List& operator=(const List& other) {
		if (this != &other) {
			if (Node_alloc_traits::propagate_on_container_copy_assignment::value)
				node_alloc_ = other.node_alloc_;
			clear();
			copy(other);
		}
		return *this;
	}

	List& operator=(List&& other) noexcept {
		if (this != &other) {
			clear();
			if (Node_alloc_traits::propagate_on_container_move_assignment::value)
				node_alloc_ = std::move(other.node_alloc_);
			move(std::move(other));
		}
		return *this;
	}


	constexpr _NODISCARD iterator begin() noexcept { return iterator(head); }

	constexpr _NODISCARD iterator end() noexcept { return iterator(nullptr, tail); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return const_iterator(head); }

	constexpr _NODISCARD const_iterator end() const noexcept { return const_iterator(nullptr, tail); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return const_iterator(head); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return const_iterator(nullptr, tail); }

	constexpr _NODISCARD reverse_iterator rbegin() noexcept { return reverse_iterator(tail); }

	constexpr _NODISCARD reverse_iterator rend() noexcept { return reverse_iterator(nullptr, tail); }

	constexpr _NODISCARD const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(tail); }

	constexpr _NODISCARD const_reverse_iterator rend() const noexcept { return const_reverse_iterator(nullptr, tail); }

	constexpr _NODISCARD const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator(tail); }

	constexpr _NODISCARD const_reverse_iterator crend() const noexcept { return const_reverse_iterator(nullptr, tail); }
};

template <typename T, typename Alloc>
void swap(List<T, Alloc>& first, List<T, Alloc>& second) noexcept {
	first.swap(second);
}


// === Deque ===

template <typename T, typename Alloc = std::allocator<T>>
class Deque {
private:
	static constexpr size_t block_size = sizeof(T) <= 1 ? 16 : sizeof(T) <= 512 ? 512 / sizeof(T) : 1;


	using T_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<T>;
	using T_alloc_traits = std::allocator_traits<T_alloc>;
	using Ptr_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<T*>;
	using Ptr_alloc_traits = std::allocator_traits<Ptr_alloc>;


	T_alloc t_alloc_;
	Ptr_alloc ptr_alloc_;

	T** map = nullptr;
	size_t map_size = 0;
	size_t start_node = 0;
	size_t start_idx = 0;
	size_t end_node = 0;
	size_t end_idx = 0;
	size_t element_count = 0;


	struct Position {
		size_t node;
		T* current_ptr;
		T* first;
		T* last;


		void set_node(T** new_node, T** map_ptr) {
			node = static_cast<size_t>(new_node - map_ptr);
			first = *new_node;
			last = first + block_size;
		}
	};

	T* allocate_block() { return T_alloc_traits::allocate(t_alloc_, block_size); }

	void deallocate_block(T* ptr) { T_alloc_traits::deallocate(t_alloc_, ptr, block_size); }

	void reallocate_map(size_t new_map_size, bool add_at_front) {
		T** new_map = Ptr_alloc_traits::allocate(ptr_alloc_, new_map_size);
		for (size_t i = 0; i < new_map_size; ++i)
			new_map[i] = nullptr;

		size_t old_nodes_count = (element_count == 0) ? 0 : (end_node - start_node + 1);
		size_t new_start_node = add_at_front ? (new_map_size - old_nodes_count) * 3 / 4 : (new_map_size - old_nodes_count) / 4;

		if (map) {
			for (size_t i = 0; i < old_nodes_count; ++i)
				new_map[new_start_node + i] = map[start_node + i];
			Ptr_alloc_traits::deallocate(ptr_alloc_, map, map_size);
		}

		map = new_map;
		map_size = new_map_size;
		start_node = new_start_node;
		end_node = start_node + (old_nodes_count > 0 ? old_nodes_count - 1 : 0);
	}

public:
	template <bool is_const>
	class Base_iterator {
		T** node_ptr;
		T* curr;
		T* first;
		T* last;
		friend class Deque<T, Alloc>;


		void update_node() {
			first = *node_ptr;
			last = first + block_size;
		}

	public:
		using iterator_category = std::random_access_iterator_tag;
		using value_type = T;
		using pointer = std::conditional_t<is_const, const T*, T*>;
		using reference = std::conditional_t<is_const, const T&, T&>;
		using difference_type = std::ptrdiff_t;


		constexpr Base_iterator(T** node_ptr_arg = nullptr, T* current = nullptr) noexcept : node_ptr(node_ptr_arg), curr(current), first(nullptr), last(nullptr) {
			if (node_ptr_arg)
				update_node();
		}

		template <bool other_const>
		constexpr Base_iterator(const Base_iterator<other_const>& other) noexcept : node_ptr(other.node_ptr), curr(other.curr), first(other.first), last(other.last) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		void move_to(difference_type step) {
			difference_type offset = (curr - *node_ptr) + step;
			if (offset >= 0 && offset < static_cast<difference_type>(block_size))
				curr += step;
			else {
				difference_type node_offset = offset > 0 ? offset / static_cast<difference_type>(block_size) : -static_cast<difference_type>((offset - 1) / block_size) - 1;
				node_ptr += node_offset;
				curr = *node_ptr + (offset - node_offset * static_cast<difference_type>(block_size));
				update_node();
			}
		}

		T* last_in_node() const { return *node_ptr + block_size; }


		constexpr _NODISCARD bool operator!=(const Base_iterator& other) const { return curr != other.curr; }

		constexpr _NODISCARD bool operator==(const Base_iterator& other) const { return curr == other.curr; }

		constexpr Base_iterator& operator++() {
			++curr;
			if (curr == last) {
				++node_ptr;
				update_node();
				curr = first;
			}
			return *this;
		}

		constexpr Base_iterator operator++(int) {
			Base_iterator temp = *this;
			++(*this);
			return temp;
		}

		constexpr Base_iterator& operator--() {
			if (curr == first) {
				--node_ptr;
				update_node();
				curr = last - 1;
			}
			else
				--curr;
			return *this;
		}

		constexpr Base_iterator operator--(int) {
			Base_iterator temp = *this;
			--(*this);
			return temp;
		}

		constexpr Base_iterator operator+(difference_type step) const {
			Base_iterator tmp = *this;
			return tmp += step;
		}

		constexpr Base_iterator operator-(difference_type step) const {
			Base_iterator tmp = *this;
			return tmp -= step;
		}

		constexpr Base_iterator& operator+=(difference_type step) {
			move_to(step);
			return *this;
		}

		constexpr Base_iterator& operator-=(difference_type step) {
			move_to(-step);
			return *this;
		}

		difference_type operator-(const Base_iterator& other) const { return (node_ptr - other.node_ptr) * static_cast<difference_type>(block_size) + (curr - first) - (other.curr - other.first); }

		constexpr _NODISCARD reference operator[](difference_type n) const {
			Base_iterator tmp = *this;
			tmp += n;
			return *tmp;
		}

		constexpr _NODISCARD bool operator<(const Base_iterator& other) const { return node_ptr != other.node_ptr ? node_ptr < other.node_ptr : curr < other.curr; }

		constexpr _NODISCARD bool operator>(const Base_iterator& other) const { return other < *this; }

		constexpr _NODISCARD bool operator<=(const Base_iterator& other) const { return !(other < *this); }

		constexpr _NODISCARD bool operator>=(const Base_iterator& other) const { return !(*this < other); }

		friend constexpr Base_iterator operator+(difference_type step, const Base_iterator& it) { return it + step; }

		constexpr _NODISCARD reference operator*() const { return *curr; }

		constexpr _NODISCARD pointer operator->() const { return curr; }
	};

	template <bool is_const>
	class Reverse_iterator {
		T** node_ptr;
		T* curr;
		T* first;
		T* last;
		friend class Deque<T, Alloc>;


		void update_node() {
			first = *node_ptr;
			last = first + block_size;
		}

	public:
		using iterator_category = std::random_access_iterator_tag;
		using value_type = T;
		using pointer = std::conditional_t<is_const, const T*, T*>;
		using reference = std::conditional_t<is_const, const T&, T&>;
		using difference_type = std::ptrdiff_t;


		constexpr Reverse_iterator(T** node_ptr_arg = nullptr, T* current = nullptr) noexcept : node_ptr(node_ptr_arg), curr(current), first(nullptr), last(nullptr) {
			if (node_ptr_arg)
				update_node();
		}

		template <bool other_const>
		constexpr Reverse_iterator(const Reverse_iterator<other_const>& other) noexcept : node_ptr(other.node_ptr), curr(other.curr), first(other.first), last(other.last) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		void move_to(difference_type step) {
			difference_type offset = (curr - *node_ptr) + step;
			if (offset >= 0 && offset < static_cast<difference_type>(block_size))
				curr += step;
			else {
				difference_type node_offset = offset > 0 ? offset / static_cast<difference_type>(block_size) : -static_cast<difference_type>((offset - 1) / block_size) - 1;
				node_ptr += node_offset;
				curr = *node_ptr + (offset - node_offset * static_cast<difference_type>(block_size));
				update_node();
			}
		}

		T* last_in_node() const { return *node_ptr + block_size; }


		constexpr _NODISCARD bool operator!=(const Reverse_iterator& other) const { return curr != other.curr; }

		constexpr _NODISCARD bool operator==(const Reverse_iterator& other) const { return curr == other.curr; }

		constexpr Reverse_iterator& operator++() {
			if (curr == first) {
				--node_ptr;
				update_node();
				curr = last - 1;
			}
			else
				--curr;
			return *this;
		}

		constexpr Reverse_iterator operator++(int) {
			Reverse_iterator temp = *this;
			++(*this);
			return temp;
		}

		constexpr Reverse_iterator& operator--() {
			++curr;
			if (curr == last) {
				++node_ptr;
				update_node();
				curr = first;
			}
			return *this;
		}

		constexpr Reverse_iterator operator--(int) {
			Reverse_iterator temp = *this;
			--(*this);
			return temp;
		}

		constexpr Reverse_iterator operator+(difference_type step) const {
			Reverse_iterator tmp = *this;
			return tmp -= step;
		}

		constexpr Reverse_iterator operator-(difference_type step) const {
			Reverse_iterator tmp = *this;
			return tmp += step;
		}

		constexpr Reverse_iterator& operator+=(difference_type step) {
			move_to(-step);
			return *this;
		}

		constexpr Reverse_iterator& operator-=(difference_type step) {
			move_to(step);
			return *this;
		}

		difference_type operator-(const Reverse_iterator& other) const { return (other.node_ptr - node_ptr) * static_cast<difference_type>(block_size) + (other.curr - other.first) - (curr - first); }

		constexpr _NODISCARD reference operator[](difference_type n) const {
			Reverse_iterator tmp = *this;
			tmp += n;
			return *tmp;
		}

		constexpr _NODISCARD bool operator<(const Reverse_iterator& other) const { return other.node_ptr != node_ptr ? node_ptr > other.node_ptr : curr > other.curr; }

		constexpr _NODISCARD bool operator>(const Reverse_iterator& other) const { return other < *this; }

		constexpr _NODISCARD bool operator<=(const Reverse_iterator& other) const { return !(other < *this); }

		constexpr _NODISCARD bool operator>=(const Reverse_iterator& other) const { return !(*this < other); }

		friend constexpr Reverse_iterator operator+(difference_type step, const Reverse_iterator& it) { return it + step; }

		constexpr _NODISCARD reference operator*() const { return *curr; }

		constexpr _NODISCARD pointer operator->() const { return curr; }
	};


	using value_type = T;
	using allocator_type = Alloc;
	using iterator = Base_iterator<false>;
	using const_iterator = Base_iterator<true>;
	using reverse_iterator = Reverse_iterator<false>;
	using const_reverse_iterator = Reverse_iterator<true>;


	Deque() : t_alloc_(), ptr_alloc_() {
		reallocate_map(8, false);
		map[start_node] = allocate_block();
		start_idx = end_idx = 0;
		end_node = start_node;
	}

	explicit Deque(const Alloc& alloc) : t_alloc_(alloc), ptr_alloc_(alloc) {
		reallocate_map(8, false);
		map[start_node] = allocate_block();
		start_idx = end_idx = 0;
		end_node = start_node;
	}

	Deque(std::initializer_list<T> ilist, const Alloc& alloc = Alloc()) : t_alloc_(alloc), ptr_alloc_(alloc) {
		reallocate_map(8, false);
		map[start_node] = allocate_block();
		start_idx = end_idx = 0;
		end_node = start_node;
		for (const auto& item : ilist)
			push_back(item);
	}

	Deque(const Deque& other) : t_alloc_(T_alloc_traits::select_on_container_copy_construction(other.t_alloc_)), ptr_alloc_(Ptr_alloc_traits::select_on_container_copy_construction(other.ptr_alloc_)) {
		size_t nodes_needed = (other.element_count + block_size - 1) / block_size;
		if (nodes_needed < 8)
			nodes_needed = 8;

		reallocate_map(nodes_needed * 2, false);
		map[start_node] = allocate_block();

		try {
			for (const auto& item : other)
				push_back(item);
		}
		catch (...) {
			clear();
			throw;
		}
	}

	Deque(const Deque& other, const Alloc& alloc) : t_alloc_(alloc), ptr_alloc_(alloc) {
		size_t nodes_needed = (other.element_count + block_size - 1) / block_size;
		if (nodes_needed < 8)
			nodes_needed = 8;

		reallocate_map(nodes_needed * 2, false);
		map[start_node] = allocate_block();

		try {
			for (const auto& item : other)
				push_back(item);
		}
		catch (...) {
			clear();
			throw;
		}
	}

	Deque(Deque&& other) noexcept : t_alloc_(std::move(other.t_alloc_)), ptr_alloc_(std::move(other.ptr_alloc_)) {
		map = nullptr;
		map_size = 0;
		start_node = 0;
		start_idx = 0;
		end_node = 0;
		end_idx = 0;
		element_count = 0;
		swap(other);
	}

	Deque(Deque&& other, const Alloc& alloc) : t_alloc_(alloc), ptr_alloc_(alloc) {
		map = nullptr;
		map_size = 0;
		start_node = 0;
		start_idx = 0;
		end_node = 0;
		end_idx = 0;
		element_count = 0;
		if (t_alloc_ == other.t_alloc_)
			swap(other);
		else {
			reallocate_map(8, false);
			map[start_node] = allocate_block();
			try {
				for (auto& item : other)
					emplace_back(std::move(item));
			}
			catch (...) {
				clear();
				throw;
			}
		}
	}

	explicit Deque(size_t count, const Alloc& alloc = Alloc()) : t_alloc_(alloc), ptr_alloc_(alloc) {
		reallocate_map(8, false);
		map[start_node] = allocate_block();
		start_idx = end_idx = 0;
		end_node = start_node;
		for (size_t i = 0; i < count; ++i)
			emplace_back(T{});
	}

	Deque(size_t initial_count, const T& value, const Alloc& alloc = Alloc()) : t_alloc_(alloc), ptr_alloc_(alloc) {
		reallocate_map(8, false);
		map[start_node] = allocate_block();
		start_idx = end_idx = 0;
		end_node = start_node;
		for (size_t i = 0; i < initial_count; ++i)
			push_back(value);
	}

	template <typename It, typename = std::enable_if_t<std::is_base_of_v<std::input_iterator_tag, typename std::iterator_traits<It>::iterator_category>>>
	Deque(It first, It last, const Alloc& alloc = Alloc()) : t_alloc_(alloc), ptr_alloc_(alloc) {
		reallocate_map(8, false);
		map[start_node] = allocate_block();
		start_idx = end_idx = 0;
		end_node = start_node;
		try {
			for (; first != last; ++first)
				push_back(*first);
		}
		catch (...) {
			clear();
			throw;
		}
	}


	~Deque() {
		clear();
		if (map) {
			for (size_t i = 0; i < map_size; ++i)
				if (map[i])
					deallocate_block(map[i]);
			Ptr_alloc_traits::deallocate(ptr_alloc_, map, map_size);
			map = nullptr;
		}
	}


	void push_back(const T& value) { emplace_back(value); }

	void push_front(const T& value) {
		if (start_idx == 0) {
			if (start_node == 0)
				reallocate_map(map_size * 2, true);
			--start_node;
			map[start_node] = allocate_block();
			start_idx = block_size;
		}
		--start_idx;
		T_alloc_traits::construct(t_alloc_, map[start_node] + start_idx, value);
		++element_count;
	}

	void pop_back() {
		if (element_count == 0)
			return;
		--end_idx;
		T_alloc_traits::destroy(t_alloc_, map[end_node] + end_idx);
		if (end_idx == 0 && end_node != start_node) {
			deallocate_block(map[end_node]);
			map[end_node] = nullptr;
			--end_node;
			end_idx = block_size;
		}
		--element_count;
	}

	void pop_front() {
		if (element_count == 0)
			return;
		T_alloc_traits::destroy(t_alloc_, map[start_node] + start_idx);
		++start_idx;
		if (start_idx == block_size && start_node != end_node) {
			deallocate_block(map[start_node]);
			map[start_node] = nullptr;
			++start_node;
			start_idx = 0;
		}
		--element_count;
	}

	void clear() noexcept {
		while (element_count > 0)
			pop_back();
		start_idx = 0;
		end_idx = 0;
		end_node = start_node;
	}

	constexpr _NODISCARD bool empty() const noexcept { return element_count == 0; }

	constexpr _NODISCARD size_t size() const noexcept { return element_count; }

	constexpr _NODISCARD size_t max_size() const noexcept { return std::numeric_limits<size_t>::max() / sizeof(T); }

	_NODISCARD T& front() { return map[start_node][start_idx]; }

	_NODISCARD const T& front() const { return map[start_node][start_idx]; }

	_NODISCARD T& back() {
		if (element_count == 0)
			throw std::out_of_range("Deque is empty");
		if (end_idx == 0)
			return map[end_node][block_size - 1];
		return map[end_node][end_idx - 1];
	}

	_NODISCARD const T& back() const {
		if (element_count == 0)
			throw std::out_of_range("Deque is empty");
		if (end_idx == 0)
			return map[end_node][block_size - 1];
		return map[end_node][end_idx - 1];
	}

	void swap(Deque& other) noexcept {
		std::swap(map, other.map);
		std::swap(map_size, other.map_size);
		std::swap(start_node, other.start_node);
		std::swap(start_idx, other.start_idx);
		std::swap(end_node, other.end_node);
		std::swap(end_idx, other.end_idx);
		std::swap(element_count, other.element_count);
	}

	void assign(size_t count, const T& value) {
		clear();
		for (size_t i = 0; i < count; ++i)
			push_back(value);
	}

	void assign(std::initializer_list<T> ilist) {
		clear();
		for (const auto& item : ilist)
			push_back(item);
	}

	template <typename InputIt>
	void assign(InputIt first, InputIt last) {
		clear();
		for (; first != last; ++first)
			push_back(*first);
	}

	template <typename... Args>
	_NODISCARD iterator emplace(const_iterator pos, Args&&... args) {
		size_t index = pos - cbegin();
		if (index < element_count / 2) {
			push_front(front());
			std::move(begin() + 1, begin() + index + 1, begin());
			iterator target = begin() + index;
			*target = T(std::forward<Args>(args)...);
			return target;
		}
		else {
			push_back(back());
			iterator target = begin() + index;
			std::move_backward(target, end() - 1, end());
			*target = T(std::forward<Args>(args)...);
			return target;
		}
	}

	template <typename... Args>
	T& emplace_back(Args&&... args) {
		if (end_idx == block_size) {
			if (end_node + 1 == map_size)
				reallocate_map(map_size * 2, false);

			T* new_block = allocate_block();
			try {
				T_alloc_traits::construct(t_alloc_, new_block, std::forward<Args>(args)...);
			}
			catch (...) {
				deallocate_block(new_block);
				throw;
			}
			++end_node;
			map[end_node] = new_block;
			end_idx = 1;
		}
		else {
			T_alloc_traits::construct(t_alloc_, map[end_node] + end_idx, std::forward<Args>(args)...);
			++end_idx;
		}
		++element_count;
		return back();
	}

	template <typename... Args>
	_NODISCARD iterator emplace_front(Args&&... args) {
		if (start_idx == 0) {
			if (start_node == 0)
				reallocate_map(map_size * 2, true);

			T* new_block = allocate_block();
			try {
				T_alloc_traits::construct(t_alloc_, new_block + block_size - 1, std::forward<Args>(args)...);
			}
			catch (...) {
				deallocate_block(new_block);
				throw;
			}
			--start_node;
			map[start_node] = new_block;
			start_idx = block_size - 1;
		}
		else {
			--start_idx;
			T_alloc_traits::construct(t_alloc_, map[start_node] + start_idx, std::forward<Args>(args)...);
		}
		++element_count;
		return begin();
	}

	_NODISCARD iterator erase(const_iterator pos) {
		size_t index = pos - cbegin();
		if (index < element_count / 2) {
			if (index > 0)
				std::move_backward(begin(), begin() + index, begin() + index + 1);
			pop_front();
			return begin() + index;
		}
		else {
			if (index < element_count - 1)
				std::move(begin() + index + 1, end(), begin() + index);
			pop_back();
			return begin() + index;
		}
	}

	_NODISCARD iterator insert(const_iterator pos, const T& value) {
		if (pos == cbegin()) {
			push_front(value);
			return begin();
		}
		else if (pos == cend()) {
			push_back(value);
			return --end();
		}
		return emplace(pos, value);
	}

	void insert(const_iterator pos, size_t count, const T& value) {
		if (count == 0)
			return;
		size_t index = pos - cbegin();
		size_t old_size = element_count;

		for (size_t i = 0; i < count; ++i)
			push_back(value);

		if (index < old_size) {
			std::move_backward(begin() + index, end() - count, end());
			std::fill(begin() + index, begin() + index + count, value);
		}
	}

	template <typename It>
	void insert(const_iterator pos, It first, It last) {
		size_t index = pos - cbegin();
		size_t old_size = element_count;
		size_t count = std::distance(first, last);

		for (auto it = first; it != last; ++it)
			push_back(*it);

		if (index < old_size) {
			std::move_backward(begin() + index, begin() + old_size, end());
			auto src = first;
			for (size_t i = 0; i < count && src != last; ++i, ++src)
				*(begin() + index + i) = *src;
		}
	}

	void insert(const_iterator pos, std::initializer_list<T> ilist) { insert(pos, ilist.begin(), ilist.end()); }

	_NODISCARD T& at(size_t index) {
		if (index >= element_count)
			throw std::out_of_range("Deque index out of range");
		return (*this)[index];
	}

	_NODISCARD const T& at(size_t index) const {
		if (index >= element_count)
			throw std::out_of_range("Deque index out of range");
		return (*this)[index];
	}

	void shrink_to_fit() {
		if (element_count == 0) {
			if (map_size > 1) {
				deallocate_block(map[start_node]);
				Ptr_alloc_traits::deallocate(ptr_alloc_, map, map_size);
				map = nullptr;
				map_size = 0;
				reallocate_map(1, false);
				map[start_node] = allocate_block();
			}
			return;
		}
		size_t needed_nodes = (start_idx + element_count + block_size - 1) / block_size;
		size_t ideal_map_size = needed_nodes * 2;
		if (ideal_map_size < 8)
			ideal_map_size = 8;

		if (map_size <= ideal_map_size)
			return;

		T** new_map = Ptr_alloc_traits::allocate(ptr_alloc_, ideal_map_size);
		for (size_t i = 0; i < ideal_map_size; ++i)
			new_map[i] = nullptr;

		size_t new_start_node = (ideal_map_size - needed_nodes) / 2;

		for (size_t i = 0; i < needed_nodes; ++i)
			new_map[new_start_node + i] = map[start_node + i];

		Ptr_alloc_traits::deallocate(ptr_alloc_, map, map_size);
		map = new_map;
		map_size = ideal_map_size;
		end_node = new_start_node + needed_nodes - 1;
		start_node = new_start_node;

		size_t total_offset = start_idx + element_count;
		end_idx = total_offset % block_size;
		if (end_idx == 0)
			end_idx = block_size;
	}

	void resize(size_t new_size) {
		if (new_size < element_count) {
			while (element_count > new_size)
				pop_back();
		}
		else {
			while (element_count < new_size)
				emplace_back(T{});
		}
	}

	void resize(size_t new_size, const T& value) {
		if (new_size < element_count) {
			while (element_count > new_size)
				pop_back();
		}
		else {
			while (element_count < new_size)
				push_back(value);
		}
	}

	Alloc get_allocator() const noexcept { return Alloc(t_alloc_); }


	Deque& operator=(const Deque& other) {
		if (this != &other) {
			if (T_alloc_traits::propagate_on_container_copy_assignment::value) {
				t_alloc_ = other.t_alloc_;
				ptr_alloc_ = other.ptr_alloc_;
			}
			Deque temp(other, get_allocator());
			swap(temp);
		}
		return *this;
	}

	Deque& operator=(Deque&& other) noexcept {
		if (this != &other) {
			clear();
			if (map) {
				for (size_t i = start_node; i <= end_node; ++i)
					if (map[i])
						deallocate_block(map[i]);
				Ptr_alloc_traits::deallocate(ptr_alloc_, map, map_size);
			}
			if (T_alloc_traits::propagate_on_container_move_assignment::value) {
				t_alloc_ = std::move(other.t_alloc_);
				ptr_alloc_ = std::move(other.ptr_alloc_);
			}
			map = other.map;
			map_size = other.map_size;
			start_node = other.start_node;
			start_idx = other.start_idx;
			end_node = other.end_node;
			end_idx = other.end_idx;
			element_count = other.element_count;

			other.map = nullptr;
			other.map_size = 0;
			other.start_node = 0;
			other.start_idx = 0;
			other.end_node = 0;
			other.end_idx = 0;
			other.element_count = 0;
		}
		return *this;
	}

	_NODISCARD T& operator[](size_t index) noexcept {
		size_t total_idx = start_idx + index;
		size_t node_offset = total_idx / block_size;
		size_t internal_idx = total_idx % block_size;
		return map[start_node + node_offset][internal_idx];
	}

	_NODISCARD const T& operator[](size_t index) const noexcept {
		size_t total_idx = start_idx + index;
		size_t node_offset = total_idx / block_size;
		size_t internal_idx = total_idx % block_size;
		return map[start_node + node_offset][internal_idx];
	}

	bool operator==(const Deque& other) const {
		if (element_count != other.element_count)
			return false;
		return std::equal(begin(), end(), other.begin());
	}

	bool operator!=(const Deque& other) const { return !(*this == other); }

	bool operator<(const Deque& other) const { return std::lexicographical_compare(begin(), end(), other.begin(), other.end()); }

	bool operator>(const Deque& other) const { return other < *this; }

	bool operator<=(const Deque& other) const { return !(*this > other); }

	bool operator>=(const Deque& other) const { return !(*this < other); }


	constexpr _NODISCARD iterator begin() noexcept { return iterator(map + start_node, map[start_node] + start_idx); }

	constexpr _NODISCARD iterator end() noexcept { return iterator(map + end_node, map[end_node] + end_idx); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return const_iterator(map + start_node, map[start_node] + start_idx); }

	constexpr _NODISCARD const_iterator end() const noexcept { return const_iterator(map + end_node, map[end_node] + end_idx); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return const_iterator(map + start_node, map[start_node] + start_idx); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return const_iterator(map + end_node, map[end_node] + end_idx); }

	constexpr _NODISCARD reverse_iterator rbegin() noexcept {
		if (empty())
			return rend();
		if (end_idx == 0)
			return reverse_iterator(map + end_node - 1, map[end_node - 1] + block_size - 1);
		return reverse_iterator(map + end_node, map[end_node] + end_idx - 1);
	}

	constexpr _NODISCARD reverse_iterator rend() noexcept {
		if (empty())
			return reverse_iterator(nullptr, nullptr);
		if (start_idx == 0) {
			if (start_node == 0)
				return reverse_iterator(nullptr, nullptr);
			return reverse_iterator(map + start_node - 1, map[start_node - 1] + block_size - 1);
		}
		return reverse_iterator(map + start_node, map[start_node] + start_idx - 1);
	}

	constexpr _NODISCARD const_reverse_iterator rbegin() const noexcept {
		if (empty())
			return rend();
		if (end_idx == 0)
			return const_reverse_iterator(map + end_node - 1, map[end_node - 1] + block_size - 1);
		return const_reverse_iterator(map + end_node, map[end_node] + end_idx - 1);
	}

	constexpr _NODISCARD const_reverse_iterator rend() const noexcept {
		if (empty())
			return const_reverse_iterator(nullptr, nullptr);
		if (start_idx == 0) {
			if (start_node == 0)
				return const_reverse_iterator(nullptr, nullptr);
			return const_reverse_iterator(map + start_node - 1, map[start_node - 1] + block_size - 1);
		}
		return const_reverse_iterator(map + start_node, map[start_node] + start_idx - 1);
	}

	constexpr _NODISCARD const_reverse_iterator crbegin() const noexcept {
		if (empty())
			return crend();
		if (end_idx == 0)
			return const_reverse_iterator(map + end_node - 1, map[end_node - 1] + block_size - 1);
		return const_reverse_iterator(map + end_node, map[end_node] + end_idx - 1);
	}

	constexpr _NODISCARD const_reverse_iterator crend() const noexcept {
		if (empty())
			return const_reverse_iterator(nullptr, nullptr);
		if (start_idx == 0) {
			if (start_node == 0)
				return const_reverse_iterator(nullptr, nullptr);
			return const_reverse_iterator(map + start_node - 1, map[start_node - 1] + block_size - 1);
		}
		return const_reverse_iterator(map + start_node, map[start_node] + start_idx - 1);
	}
};


// === Stack ===

template <typename T, typename Container = Deque<T>>
class Stack {
protected:
	Container underlying_container;

public:
	using container_type = Container;
	using value_type = typename Container::value_type;
	using size_type = size_t;
	using reference = T&;
	using const_reference = const T&;
	using pointer = T*;
	using const_pointer = const T*;


	constexpr Stack() : underlying_container() { }

	explicit Stack(const Container& cont) : underlying_container(cont) { }

	explicit Stack(Container&& cont) noexcept : underlying_container(std::move(cont)) { }


	void push(T&& value) { underlying_container.push_back(std::move(value)); }

	void push(const T& value) { underlying_container.push_back(value); }

	void pop() { underlying_container.pop_back(); }

	template <typename... Args>
	void emplace(Args&&... args) {
		underlying_container.emplace_back(std::forward<Args>(args)...);
	}

	_NODISCARD T& top() { return underlying_container.back(); }

	_NODISCARD const T& top() const { return underlying_container.back(); }

	constexpr _NODISCARD bool full() const noexcept { return false; }

	constexpr _NODISCARD bool empty() const noexcept { return underlying_container.empty(); }

	constexpr _NODISCARD size_t max_size() const noexcept { return static_cast<size_type>(-1); }

	constexpr _NODISCARD size_t size() const noexcept { return underlying_container.size(); }

	void swap(Stack& other) noexcept { std::swap(underlying_container, other.underlying_container); }

	auto get_allocator() const noexcept { return underlying_container.get_allocator(); }


	bool operator==(const Stack& other) const { return underlying_container == other.underlying_container; }

	bool operator!=(const Stack& other) const { return !(*this == other); }

	bool operator<(const Stack& other) const { return underlying_container < other.underlying_container; }

	bool operator<=(const Stack& other) const { return underlying_container <= other.underlying_container; }

	bool operator>(const Stack& other) const { return underlying_container > other.underlying_container; }

	bool operator>=(const Stack& other) const { return underlying_container >= other.underlying_container; }

	Stack& operator=(const Stack& other) {
		if (this != &other)
			underlying_container = other.underlying_container;
		return *this;
	}

	Stack& operator=(Stack&& other) noexcept {
		if (this != &other)
			underlying_container = std::move(other.underlying_container);
		return *this;
	}
};

template <typename T, typename Container>
void swap(Stack<T, Container>& first, Stack<T, Container>& second) noexcept {
	first.swap(second);
}


// === Queue ===

template <typename T, typename Container = Deque<T>>
class Queue {
protected:
	Container underlying_container;

public:
	using container_type = Container;
	using value_type = typename Container::value_type;
	using size_type = size_t;
	using reference = T&;
	using const_reference = const T&;
	using pointer = T*;
	using const_pointer = const T*;


	constexpr Queue() : underlying_container() { }

	explicit Queue(const Container& cont) : underlying_container(cont) { }

	explicit Queue(Container&& cont) noexcept : underlying_container(std::move(cont)) { }


	void pop() { underlying_container.pop_front(); }

	void push(const T& value) { underlying_container.push_back(value); }

	void push(T&& value) { underlying_container.push_back(std::move(value)); }

	template <typename... Args>
	void emplace(Args&&... args) {
		underlying_container.emplace_back(std::forward<Args>(args)...);
	}

	_NODISCARD T& front() { return underlying_container.front(); }

	_NODISCARD const T& front() const { return underlying_container.front(); }

	_NODISCARD T& back() { return underlying_container.back(); }

	_NODISCARD const T& back() const { return underlying_container.back(); }

	constexpr _NODISCARD bool full() const noexcept { return false; }

	constexpr _NODISCARD bool empty() const noexcept { return underlying_container.empty(); }

	constexpr _NODISCARD size_t max_size() const noexcept { return static_cast<size_type>(-1); }

	constexpr _NODISCARD size_t size() const noexcept { return underlying_container.size(); }

	void swap(Queue& other) noexcept { std::swap(underlying_container, other.underlying_container); }

	auto get_allocator() const noexcept { return underlying_container.get_allocator(); }


	bool operator==(const Queue& other) const { return underlying_container == other.underlying_container; }

	bool operator!=(const Queue& other) const { return !(*this == other); }

	bool operator<(const Queue& other) const { return underlying_container < other.underlying_container; }

	bool operator<=(const Queue& other) const { return underlying_container <= other.underlying_container; }

	bool operator>(const Queue& other) const { return underlying_container > other.underlying_container; }

	bool operator>=(const Queue& other) const { return underlying_container >= other.underlying_container; }

	Queue& operator=(const Queue& other) {
		if (this != &other)
			underlying_container = other.underlying_container;

		return *this;
	}

	Queue& operator=(Queue&& other) noexcept {
		if (this != &other)
			underlying_container = std::move(other.underlying_container);

		return *this;
	}
};

template <typename T, typename Container>
void swap(Queue<T, Container>& first, Queue<T, Container>& second) noexcept {
	first.swap(second);
}


// === Binary tree ===

enum class Color : uint8_t { BLACK, RED };

template <typename T, typename Compare = std::less<T>, typename Alloc = std::allocator<T>>
class Binary_tree {
private:
	Compare comp;


	struct Node {
		T data;
		Node* left;
		Node* right;
		Node* parent = nullptr;
		Color color;


		Node(const T& node_value, Node* nil, Node* pointer = nullptr, Color node_color = Color::RED) : data(node_value), left(nil), right(nil), parent(pointer), color(node_color) { }

		Node(T&& node_value, Node* nil, Node* pointer = nullptr, Color node_color = Color::RED) : data(std::move(node_value)), left(nil), right(nil), parent(pointer), color(node_color) { }

		Node(Color node_color) noexcept(std::is_nothrow_default_constructible_v<T>) : data(), left(this), right(this), parent(this), color(node_color) { }
	};


	using Node_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<Node>;
	using Node_alloc_traits = std::allocator_traits<Node_alloc>;


	Node_alloc node_alloc_;
	Node* nil = nullptr;
	Node* root = nullptr;
	size_t node_count = 0;


	template <typename... Args>
	Node* make_node(Args&&... args) {
		Node* allocated_node_ptr = Node_alloc_traits::allocate(node_alloc_, 1);
		try {
			Node_alloc_traits::construct(node_alloc_, allocated_node_ptr, std::forward<Args>(args)...);
		}
		catch (...) {
			Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
			throw;
		}
		return allocated_node_ptr;
	}

	void free_node(Node* allocated_node_ptr) noexcept {
		Node_alloc_traits::destroy(node_alloc_, allocated_node_ptr);
		Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
	}

	void init_sentinel() {
		nil = make_node(Color::BLACK);
		root = nil;
	}

	void destroy_tree(Node* node) {
		if (node == nil || node == nullptr)
			return;
		destroy_tree(node->left);
		destroy_tree(node->right);
		free_node(node);
	}

	void transplant(Node* old_node, Node* replacement) {
		if (old_node->parent == nil)
			root = replacement;
		else if (old_node == old_node->parent->left)
			old_node->parent->left = replacement;
		else
			old_node->parent->right = replacement;
		replacement->parent = old_node->parent;
	}

	void deleter(Node* node_to_delete) {
		if (node_to_delete == nil)
			return;

		Node* moved_node = node_to_delete;
		Node* child_to_fix = node_to_delete;
		Color moved_node_original_color = moved_node->color;

		if (node_to_delete->left == nil) {
			child_to_fix = node_to_delete->right;
			transplant(node_to_delete, node_to_delete->right);
		}
		else if (node_to_delete->right == nil) {
			child_to_fix = node_to_delete->left;
			transplant(node_to_delete, node_to_delete->left);
		}
		else {
			moved_node = find_min(node_to_delete->right);
			moved_node_original_color = moved_node->color;
			child_to_fix = moved_node->right;

			if (moved_node->parent == node_to_delete)
				child_to_fix->parent = moved_node;
			else {
				transplant(moved_node, moved_node->right);
				moved_node->right = node_to_delete->right;
				moved_node->right->parent = moved_node;
			}
			transplant(node_to_delete, moved_node);
			moved_node->left = node_to_delete->left;
			moved_node->left->parent = moved_node;
			moved_node->color = node_to_delete->color;
		}
		free_node(node_to_delete);
		--node_count;

		if (moved_node_original_color == Color::BLACK)
			fix_delete(child_to_fix);
	}

	Node* find_min(Node* node) const {
		if (node == nil)
			return nil;

		while (node->left != nil)
			node = node->left;
		return node;
	}

	void copy_tree(Node*& dest, Node* const& src, Node* parent_node, Node* source_nil) {
		if (src == source_nil) {
			dest = nil;
			return;
		}

		try {
			dest = make_node(src->data, nil, parent_node, src->color);
			copy_tree(dest->left, src->left, dest, source_nil);
			copy_tree(dest->right, src->right, dest, source_nil);
		}
		catch (...) {
			destroy_tree(dest);
			dest = nil;
			throw;
		}
	}

	void rotate_left(Node* node) {
		Node* pivot = node->right;
		node->right = pivot->left;

		if (pivot->left != nil)
			pivot->left->parent = node;

		pivot->parent = node->parent;

		if (node->parent == nil)
			root = pivot;
		else if (node == node->parent->left)
			node->parent->left = pivot;
		else
			node->parent->right = pivot;

		pivot->left = node;
		node->parent = pivot;
	}

	void rotate_right(Node* node) {
		Node* pivot = node->left;
		node->left = pivot->right;

		if (pivot->right != nil)
			pivot->right->parent = node;

		pivot->parent = node->parent;

		if (node->parent == nil)
			root = pivot;
		else if (node == node->parent->right)
			node->parent->right = pivot;
		else
			node->parent->left = pivot;

		pivot->right = node;
		node->parent = pivot;
	}

public:
	template <bool is_const>
	class Base_iterator {
		Node* curr_node;
		Node** root_ptr;
		friend class Binary_tree<T, Compare, Alloc>;

	public:
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = std::conditional_t<is_const, const T*, T*>;
		using reference = std::conditional_t<is_const, const T&, T&>;


		constexpr Base_iterator() : curr_node(nullptr), root_ptr(nullptr) { }

		constexpr Base_iterator(Node* node, Node** root_node) : curr_node(node), root_ptr(root_node) { }

		template <bool other_const>
		constexpr Base_iterator(const Base_iterator<other_const>& other) noexcept : curr_node(other.curr_node), root_ptr(other.root_ptr) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD Node* get_node() const { return curr_node; }


		constexpr _NODISCARD bool operator!=(const Base_iterator& other) const { return curr_node != other.curr_node; }

		constexpr _NODISCARD bool operator==(const Base_iterator& other) const { return curr_node == other.curr_node; }

		constexpr Base_iterator& operator++() {
			if (curr_node == nullptr)
				return *this;

			if (curr_node->right != curr_node->right->left) {
				curr_node = curr_node->right;

				while (curr_node->left != curr_node->left->left)
					curr_node = curr_node->left;
			}
			else {
				Node* parent = curr_node->parent;

				while (parent != parent->left && curr_node == parent->right) {
					curr_node = parent;
					parent = parent->parent;
				}
				if (parent->right == parent)
					curr_node = nullptr;
				else
					curr_node = parent;
			}
			return *this;
		}

		constexpr Base_iterator& operator--() {
			if (curr_node == nullptr) {
				curr_node = root_ptr ? *root_ptr : nullptr;

				if (!curr_node || curr_node == curr_node->left)
					return *this;

				while (curr_node->right != curr_node->right->left)
					curr_node = curr_node->right;
				return *this;
			}

			if (curr_node->left != curr_node->left->left) {
				curr_node = curr_node->left;

				while (curr_node->right != curr_node->right->left)
					curr_node = curr_node->right;
			}
			else {
				Node* parent = curr_node->parent;

				while (parent != parent->right && curr_node == parent->left) {
					curr_node = parent;
					parent = parent->parent;
				}
				curr_node = (parent->left == parent) ? nullptr : parent;
			}
			return *this;
		}

		constexpr _NODISCARD reference operator*() const { return curr_node->data; }

		constexpr _NODISCARD pointer operator->() const { return &curr_node->data; }
	};

	template <bool is_const>
	class Reverse_iterator {
		Node* curr_node;
		Node** root_ptr;
		friend class Binary_tree<T, Compare, Alloc>;

	public:
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = std::conditional_t<is_const, const T*, T*>;
		using reference = std::conditional_t<is_const, const T&, T&>;


		constexpr Reverse_iterator() : curr_node(nullptr), root_ptr(nullptr) { }

		constexpr Reverse_iterator(Node* node, Node** root_node) : curr_node(node), root_ptr(root_node) { }

		template <bool other_const>
		constexpr Reverse_iterator(const Reverse_iterator<other_const>& other) noexcept : curr_node(other.curr_node), root_ptr(other.root_ptr) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD Node* get_node() const { return curr_node; }


		constexpr _NODISCARD bool operator!=(const Reverse_iterator& other) const { return curr_node != other.curr_node; }

		constexpr _NODISCARD bool operator==(const Reverse_iterator& other) const { return curr_node == other.curr_node; }

		constexpr Reverse_iterator& operator++() {
			if (curr_node == nullptr) {
				curr_node = root_ptr ? *root_ptr : nullptr;

				if (!curr_node || curr_node == curr_node->left)
					return *this;

				while (curr_node->right != curr_node->right->left)
					curr_node = curr_node->right;
				return *this;
			}

			if (curr_node->left != curr_node->left->left) {
				curr_node = curr_node->left;

				while (curr_node->right != curr_node->right->left)
					curr_node = curr_node->right;
			}
			else {
				Node* parent = curr_node->parent;

				while (parent != parent->right && curr_node == parent->left) {
					curr_node = parent;
					parent = parent->parent;
				}
				curr_node = (parent->left == parent) ? nullptr : parent;
			}
			return *this;
		}

		constexpr Reverse_iterator& operator--() {
			if (curr_node == nullptr)
				return *this;

			if (curr_node->right != curr_node->right->left) {
				curr_node = curr_node->right;

				while (curr_node->left != curr_node->left->left)
					curr_node = curr_node->left;
			}
			else {
				Node* parent = curr_node->parent;

				while (parent != parent->left && curr_node == parent->right) {
					curr_node = parent;
					parent = parent->parent;
				}
				if (parent->right == parent)
					curr_node = nullptr;
				else
					curr_node = parent;
			}
			return *this;
		}

		constexpr _NODISCARD reference operator*() const { return curr_node->data; }

		constexpr _NODISCARD pointer operator->() const { return &curr_node->data; }
	};


	using value_type = T;
	using iterator = Base_iterator<false>;
	using const_iterator = Base_iterator<true>;
	using reverse_iterator = Reverse_iterator<false>;
	using const_reverse_iterator = Reverse_iterator<true>;

private:
	Node* detach_node(iterator pos) {
		Node* target = pos.get_node();
		if (target == nil || target == nullptr)
			return nil;

		Node* node_to_move = target;
		Node* child_to_fix = nil;
		Color original_color = node_to_move->color;

		if (target->left == nil) {
			child_to_fix = target->right;
			transplant(target, target->right);
		}
		else if (target->right == nil) {
			child_to_fix = target->left;
			transplant(target, target->left);
		}
		else {
			node_to_move = find_min(target->right);
			original_color = node_to_move->color;
			child_to_fix = node_to_move->right;

			if (node_to_move->parent == target)
				child_to_fix->parent = node_to_move;
			else {
				transplant(node_to_move, node_to_move->right);
				node_to_move->right = target->right;
				node_to_move->right->parent = node_to_move;
			}
			transplant(target, node_to_move);
			node_to_move->left = target->left;
			node_to_move->left->parent = node_to_move;
			node_to_move->color = target->color;
		}
		if (original_color == Color::BLACK)
			fix_delete(child_to_fix);
		--node_count;

		target->left = target->right = target->parent = nil;
		target->color = Color::RED;
		return target;
	}

	Node* detach_node(const_iterator pos) { return detach_node(iterator(const_cast<Node*>(pos.get_node()), &root)); }

	void attach_node(Node* new_node) {
		if (new_node == nil || new_node == nullptr)
			return;

		Node* potential_parent = nil;
		Node* current_node = root;

		while (current_node != nil) {
			potential_parent = current_node;
			if (comp(new_node->data, current_node->data))
				current_node = current_node->left;
			else if (comp(current_node->data, new_node->data))
				current_node = current_node->right;
			else
				return;
		}
		new_node->parent = potential_parent;
		if (potential_parent == nil)
			root = new_node;
		else if (comp(new_node->data, potential_parent->data))
			potential_parent->left = new_node;
		else
			potential_parent->right = new_node;

		new_node->left = nil;
		new_node->right = nil;
		new_node->color = Color::RED;

		fix_insert(new_node);
		++node_count;
	}


	template <typename Key2, typename T2, typename C2, typename A2>
	friend class Map;

	template <typename Key2, typename T2, typename C2, typename A2>
	friend class Multimap;

	template <typename Key, typename C, typename A>
	friend class Set;

	template <typename Key, typename C, typename A>
	friend class Multiset;

public:
	constexpr explicit Binary_tree(const Compare& comparator = Compare(), const Alloc& alloc = Alloc()) : comp(comparator), node_alloc_(alloc) { init_sentinel(); }

	Binary_tree(std::initializer_list<T> init_list, const Compare& comparator = Compare(), const Alloc& alloc = Alloc()) : comp(comparator), node_alloc_(alloc) {
		init_sentinel();
		for (const auto& value : init_list)
			insert(value);
	}

	Binary_tree(const Binary_tree& other) : comp(other.comp), node_alloc_(Node_alloc_traits::select_on_container_copy_construction(other.node_alloc_)) {
		init_sentinel();
		if (other.root != other.nil) {
			copy_tree(this->root, other.root, nil, other.nil);
			node_count = other.node_count;
		}
	}

	Binary_tree(Binary_tree&& other) noexcept : comp(std::move(other.comp)), node_alloc_(std::move(other.node_alloc_)), root(other.root), nil(other.nil), node_count(other.node_count) {
		other.init_sentinel();
		other.node_count = 0;
	}


	~Binary_tree() {
		clear();
		free_node(nil);
	}


	void clear() {
		if (root == nil)
			return;
		destroy_tree(root);
		root = nil;
		node_count = 0;
	}

	constexpr _NODISCARD size_t size() const { return node_count; }

	constexpr _NODISCARD bool empty() const noexcept { return node_count == 0; }

	constexpr _NODISCARD size_t max_size() const noexcept { return std::numeric_limits<size_t>::max() / sizeof(Node); }

	void swap(Binary_tree& other) noexcept {
		std::swap(root, other.root);
		std::swap(nil, other.nil);
		std::swap(node_count, other.node_count);
		std::swap(comp, other.comp);
	}

	_NODISCARD const_iterator find(const T& value) const {
		const Node* node = root;

		while (node != nil) {
			if (comp(node->data, value))
				node = node->right;
			else if (comp(value, node->data))
				node = node->left;
			else
				return const_iterator(const_cast<Node*>(node), const_cast<Node**>(&root));
		}
		return cend();
	}

	_NODISCARD iterator find(const T& value) {
		Node* node = root;

		while (node != nil) {
			if (comp(node->data, value))
				node = node->right;
			else if (comp(value, node->data))
				node = node->left;
			else
				return iterator(node, &root);
		}
		return end();
	}

	_NODISCARD const_iterator lower_bound(const T& value) const {
		const Node* node = root;
		const Node* result = nil;

		while (node != nil) {
			if (!comp(node->data, value)) {
				result = node;
				node = node->left;
			}
			else
				node = node->right;
		}
		return (result == nil) ? cend() : const_iterator(const_cast<Node*>(result), const_cast<Node**>(&root));
	}

	_NODISCARD const_iterator upper_bound(const T& value) const {
		const Node* node = root;
		const Node* result = nil;

		while (node != nil) {
			if (comp(value, node->data)) {
				result = node;
				node = node->left;
			}
			else
				node = node->right;
		}
		return (result == nil) ? cend() : const_iterator(const_cast<Node*>(result), const_cast<Node**>(&root));
	}

	_NODISCARD iterator lower_bound(const T& value) {
		Node* node = root;
		Node* result = nil;

		while (node != nil) {
			if (!comp(node->data, value)) {
				result = node;
				node = node->left;
			}
			else
				node = node->right;
		}
		return (result == nil) ? end() : iterator(result, &root);
	}

	_NODISCARD iterator upper_bound(const T& value) {
		Node* node = root;
		Node* result = nil;

		while (node != nil) {
			if (comp(value, node->data)) {
				result = node;
				node = node->left;
			}
			else
				node = node->right;
		}
		return (result == nil) ? end() : iterator(result, &root);
	}

	template <typename... Args>
	iterator emplace_hint(const_iterator hint, Args&&... args) {
		(void)hint;
		return emplace(std::forward<Args>(args)...).first;
	}

	template <typename... Args>
	_NODISCARD std::pair<iterator, bool> emplace(Args&&... args) {
		return insert(T(std::forward<Args>(args)...));
	}

	_NODISCARD iterator insert(const_iterator hint, const T& value) {
		if (empty() || hint == end())
			return insert(value).first;

		Node* h_node = const_cast<Node*>(hint.get_node());

		if (comp(value, h_node->data)) {
			auto it = lower_bound(value);
			if (it == end() || *it != value)
				return emplace_hint(const_iterator(h_node, &root), std::move(value));
		}
		return insert(value).first;
	}

	std::pair<iterator, bool> insert(const T& value) {
		Node* potential_parent = nil;
		Node* current_node = root;

		while (current_node != nil) {
			potential_parent = current_node;
			if (comp(value, current_node->data))
				current_node = current_node->left;
			else if (comp(current_node->data, value))
				current_node = current_node->right;
			else
				return {iterator(current_node, &root), false};
		}
		Node* added_node = make_node(value, nil, potential_parent);

		if (potential_parent == nil)
			root = added_node;
		else if (comp(added_node->data, potential_parent->data))
			potential_parent->left = added_node;
		else
			potential_parent->right = added_node;

		fix_insert(added_node);
		++node_count;
		return {iterator(added_node, &root), true};
	}

	iterator erase(iterator position) {
		if (position == end())
			return end();

		iterator next(position.get_node(), &root);
		++next;

		deleter(position.get_node());
		return next;
	}

	iterator erase(const_iterator position) {
		if (position == cend())
			return end();

		iterator next(const_cast<Node*>(position.get_node()), &root);
		++next;

		deleter(const_cast<Node*>(position.get_node()));
		return next;
	}

	iterator erase(const_iterator first, const_iterator last) {
		while (first != last)
			first = erase(first);
		return iterator(const_cast<Node*>(last.get_node()), &root);
	}

	size_t erase(const T& value) {
		auto it = find(value);
		if (it != end()) {
			erase(it);
			return 1;
		}
		return 0;
	}

	_NODISCARD std::pair<iterator, iterator> equal_range(const T& value) { return {lower_bound(value), upper_bound(value)}; }

	_NODISCARD std::pair<const_iterator, const_iterator> equal_range(const T& value) const { return {lower_bound(value), upper_bound(value)}; }

	std::pair<iterator, bool> insert_unique(const T& value) {
		Node* potential_parent = nil;
		Node* current_node = root;

		while (current_node != nil) {
			potential_parent = current_node;
			if (comp(value, current_node->data))
				current_node = current_node->left;
			else if (comp(current_node->data, value))
				current_node = current_node->right;
			else
				return {iterator(current_node, &root), false};
		}

		Node* new_node = make_node(value, nil, potential_parent);
		if (potential_parent == nil)
			root = new_node;
		else if (comp(value, potential_parent->data))
			potential_parent->left = new_node;
		else
			potential_parent->right = new_node;

		fix_insert(new_node);
		++node_count;
		return {iterator(new_node, &root), true};
	}

	iterator insert_multi(const T& value) {
		Node* potential_parent = nil;
		Node* current_node = root;

		while (current_node != nil) {
			potential_parent = current_node;
			if (comp(value, current_node->data))
				current_node = current_node->left;
			else
				current_node = current_node->right;
		}

		Node* new_node = make_node(value, nil, potential_parent);
		if (potential_parent == nil)
			root = new_node;
		else if (comp(value, potential_parent->data))
			potential_parent->left = new_node;
		else
			potential_parent->right = new_node;

		fix_insert(new_node);
		++node_count;
		return iterator(new_node, &root);
	}

	iterator insert_multi(T&& value) {
		Node* potential_parent = nil;
		Node* current_node = root;

		while (current_node != nil) {
			potential_parent = current_node;
			if (comp(value, current_node->data))
				current_node = current_node->left;
			else
				current_node = current_node->right;
		}

		Node* new_node = make_node(std::move(value), nil, potential_parent);
		if (potential_parent == nil)
			root = new_node;
		else if (comp(new_node->data, potential_parent->data))
			potential_parent->left = new_node;
		else
			potential_parent->right = new_node;

		fix_insert(new_node);
		++node_count;
		return iterator(new_node, &root);
	}

	_NODISCARD size_t count(const T& value) const { return find(value) != cend() ? 1 : 0; }

	_NODISCARD bool contains(const T& value) const { return find(value) != cend(); }

	_NODISCARD Compare key_comp() const { return comp; }

	_NODISCARD Compare value_comp() const { return comp; }

	Alloc get_allocator() const noexcept { return Alloc(node_alloc_); }

private:
	void fix_insert(Node* new_node) {
		while (new_node->parent->color == Color::RED) {
			if (new_node->parent == new_node->parent->parent->left) {
				Node* uncle = new_node->parent->parent->right;
				if (uncle->color == Color::RED) {
					new_node->parent->color = Color::BLACK;
					uncle->color = Color::BLACK;
					new_node->parent->parent->color = Color::RED;
					new_node = new_node->parent->parent;
				}
				else {
					if (new_node == new_node->parent->right) {
						new_node = new_node->parent;
						rotate_left(new_node);
					}
					new_node->parent->color = Color::BLACK;
					new_node->parent->parent->color = Color::RED;
					rotate_right(new_node->parent->parent);
				}
			}
			else {
				Node* uncle = new_node->parent->parent->left;
				if (uncle->color == Color::RED) {
					new_node->parent->color = Color::BLACK;
					uncle->color = Color::BLACK;
					new_node->parent->parent->color = Color::RED;
					new_node = new_node->parent->parent;
				}
				else {
					if (new_node == new_node->parent->left) {
						new_node = new_node->parent;
						rotate_right(new_node);
					}
					new_node->parent->color = Color::BLACK;
					new_node->parent->parent->color = Color::RED;
					rotate_left(new_node->parent->parent);
				}
			}
			if (new_node == root)
				break;
		}
		root->color = Color::BLACK;
	}

	void fix_delete(Node* current) {
		while (current != root && current->color == Color::BLACK) {
			if (current == current->parent->left) {
				Node* sibling = current->parent->right;
				if (sibling == nil) {
					current = current->parent;
					continue;
				}
				if (sibling->color == Color::RED) {
					sibling->color = Color::BLACK;
					current->parent->color = Color::RED;
					rotate_left(current->parent);
					sibling = current->parent->right;
				}
				if (sibling->left->color == Color::BLACK && sibling->right->color == Color::BLACK) {
					sibling->color = Color::RED;
					current = current->parent;
				}
				else {
					if (sibling->right->color == Color::BLACK) {
						sibling->left->color = Color::BLACK;
						sibling->color = Color::RED;
						rotate_right(sibling);
						sibling = current->parent->right;
					}
					sibling->color = current->parent->color;
					current->parent->color = Color::BLACK;
					sibling->right->color = Color::BLACK;
					rotate_left(current->parent);
					current = root;
				}
			}
			else {
				Node* sibling = current->parent->left;
				if (sibling == nil) {
					current = current->parent;
					continue;
				}
				if (sibling->color == Color::RED) {
					sibling->color = Color::BLACK;
					current->parent->color = Color::RED;
					rotate_right(current->parent);
					sibling = current->parent->left;
				}
				if (sibling->right->color == Color::BLACK && sibling->left->color == Color::BLACK) {
					sibling->color = Color::RED;
					current = current->parent;
				}
				else {
					if (sibling->left->color == Color::BLACK) {
						sibling->right->color = Color::BLACK;
						sibling->color = Color::RED;
						rotate_left(sibling);
						sibling = current->parent->left;
					}
					sibling->color = current->parent->color;
					current->parent->color = Color::BLACK;
					sibling->left->color = Color::BLACK;
					rotate_right(current->parent);
					current = root;
				}
			}
		}
		current->color = Color::BLACK;
	}

public:
	Binary_tree& operator=(const Binary_tree& other) {
		if (this != &other) {
			clear();
			if (Node_alloc_traits::propagate_on_container_copy_assignment::value)
				node_alloc_ = other.node_alloc_;
			copy_tree(this->root, other.root, nil, other.nil);
			node_count = other.node_count;
		}
		return *this;
	}

	Binary_tree& operator=(Binary_tree&& other) noexcept {
		if (this != &other) {
			clear();
			free_node(nil);
			if (Node_alloc_traits::propagate_on_container_move_assignment::value)
				node_alloc_ = std::move(other.node_alloc_);
			root = other.root;
			nil = other.nil;
			node_count = other.node_count;

			other.init_sentinel();
			other.node_count = 0;
		}
		return *this;
	}

	_NODISCARD bool operator==(const Binary_tree& other) const {
		if (this->node_count != other.node_count)
			return false;

		return std::equal(this->begin(), this->end(), other.begin());
	}

	_NODISCARD bool operator!=(const Binary_tree& other) const { return !(*this == other); }


	constexpr _NODISCARD iterator begin() noexcept {
		if (root == nil)
			return end();

		Node* node = root;

		while (node->left != nil)
			node = node->left;

		return iterator(node, &root);
	}

	constexpr _NODISCARD iterator end() noexcept { return iterator(nullptr, &root); }

	constexpr _NODISCARD const_iterator begin() const noexcept {
		if (root == nil)
			return end();

		Node* node = root;

		while (node->left != nil)
			node = node->left;

		return const_iterator(node, const_cast<Node**>(&root));
	}

	constexpr _NODISCARD const_iterator end() const noexcept { return const_iterator(nullptr, const_cast<Node**>(&root)); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept {
		if (root == nil)
			return cend();

		Node* node = root;

		while (node->left != nil)
			node = node->left;

		return const_iterator(node, const_cast<Node**>(&root));
	}

	constexpr _NODISCARD const_iterator cend() const noexcept { return const_iterator(nullptr, const_cast<Node**>(&root)); }

	constexpr _NODISCARD reverse_iterator rbegin() noexcept {
		if (root == nil)
			return rend();

		Node* node = root;

		while (node->right != nil)
			node = node->right;

		return reverse_iterator(node, &root);
	}

	constexpr _NODISCARD reverse_iterator rend() noexcept { return reverse_iterator(nullptr, &root); }

	constexpr _NODISCARD const_reverse_iterator rbegin() const noexcept {
		if (root == nil)
			return rend();

		Node* node = root;

		while (node->right != nil)
			node = node->right;

		return const_reverse_iterator(node, const_cast<Node**>(&root));
	}

	constexpr _NODISCARD const_reverse_iterator rend() const noexcept { return const_reverse_iterator(nullptr, const_cast<Node**>(&root)); }

	constexpr _NODISCARD const_reverse_iterator crbegin() const noexcept {
		if (root == nil)
			return crend();

		Node* node = root;

		while (node->right != nil)
			node = node->right;

		return const_reverse_iterator(node, const_cast<Node**>(&root));
	}

	constexpr _NODISCARD const_reverse_iterator crend() const noexcept { return const_reverse_iterator(nullptr, const_cast<Node**>(&root)); }
};

template <typename T, typename Compare, typename Alloc>
void swap(Binary_tree<T, Compare, Alloc>& first, Binary_tree<T, Compare, Alloc>& second) noexcept {
	first.swap(second);
}


// === Vector ===

template <typename T, typename Alloc = std::allocator<T>>
class Vector {
private:
	using T_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<T>;
	using T_alloc_traits = std::allocator_traits<T_alloc>;


	T_alloc t_alloc_;
	T* v_data = nullptr;
	size_t v_size = 0;
	size_t v_capacity = 0;


	T* allocate(size_t allocation_count) {
		if (allocation_count == 0)
			return nullptr;
		return T_alloc_traits::allocate(t_alloc_, allocation_count);
	}

	void deallocate(T* ptr, size_t allocation_count) noexcept {
		if (ptr)
			T_alloc_traits::deallocate(t_alloc_, ptr, allocation_count);
	}

	void reallocate(size_t new_capacity) {
		T* new_block = allocate(new_capacity);
		size_t constructed = 0;

		try {
			for (size_t i = 0; i < v_size; ++i) {
				T_alloc_traits::construct(t_alloc_, new_block + i, std::move_if_noexcept(v_data[i]));
				++constructed;
			}
		}
		catch (...) {
			for (size_t i = 0; i < constructed; ++i)
				T_alloc_traits::destroy(t_alloc_, new_block + i);
			deallocate(new_block, new_capacity);
			throw;
		}

		for (size_t i = 0; i < v_size; ++i)
			T_alloc_traits::destroy(t_alloc_, v_data + i);

		deallocate(v_data, v_capacity);
		v_data = new_block;
		v_capacity = new_capacity;
	}

public:
	template <bool is_const>
	class Base_iterator {
		using elements = std::conditional_t<is_const, const T*, T*>;
		elements curr;
		friend class Vector<T, Alloc>;

	public:
		using iterator_category = std::random_access_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = elements;
		using reference = std::conditional_t<is_const, const T&, T&>;


		constexpr Base_iterator() : curr(nullptr) { }

		constexpr Base_iterator(elements element_ptr) : curr(element_ptr) { }

		template <bool other_const>
		constexpr Base_iterator(const Base_iterator<other_const>& other) noexcept : curr(other.curr) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD bool operator!=(const Base_iterator& other) const { return curr != other.curr; }

		constexpr _NODISCARD bool operator==(const Base_iterator& other) const { return curr == other.curr; }

		constexpr Base_iterator& operator++() {
			++curr;
			return *this;
		}

		constexpr Base_iterator& operator--() {
			--curr;
			return *this;
		}

		constexpr Base_iterator operator+(difference_type step) const { return Base_iterator(curr + step); }

		constexpr Base_iterator operator-(difference_type step) const { return Base_iterator(curr - step); }

		constexpr difference_type operator-(const Base_iterator& other) const { return curr - other.curr; }

		constexpr Base_iterator& operator+=(difference_type step) {
			curr += step;
			return *this;
		}

		constexpr Base_iterator& operator-=(difference_type step) {
			curr -= step;
			return *this;
		}

		constexpr Base_iterator operator++(int) {
			Base_iterator tmp = *this;
			++curr;
			return tmp;
		}

		constexpr Base_iterator operator--(int) {
			Base_iterator tmp = *this;
			--curr;
			return tmp;
		}

		constexpr _NODISCARD reference operator[](difference_type n) const { return curr[n]; }

		constexpr _NODISCARD bool operator<(const Base_iterator& other) const { return curr < other.curr; }

		constexpr _NODISCARD bool operator>(const Base_iterator& other) const { return curr > other.curr; }

		constexpr _NODISCARD bool operator<=(const Base_iterator& other) const { return curr <= other.curr; }

		constexpr _NODISCARD bool operator>=(const Base_iterator& other) const { return curr >= other.curr; }

		friend constexpr Base_iterator operator+(difference_type step, const Base_iterator& it) { return Base_iterator(it.curr + step); }

		constexpr _NODISCARD reference operator*() const { return *curr; }

		constexpr _NODISCARD pointer operator->() const { return curr; }
	};

	template <bool is_const>
	class Reverse_iterator {
		using elements = std::conditional_t<is_const, const T*, T*>;
		elements curr;
		elements begin_ptr;
		friend class Vector<T, Alloc>;

	public:
		using iterator_category = std::random_access_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = elements;
		using reference = std::conditional_t<is_const, const T&, T&>;

		constexpr Reverse_iterator() : curr(nullptr), begin_ptr(nullptr) { }

		constexpr Reverse_iterator(elements element_ptr, elements begin_pointer) : curr(element_ptr), begin_ptr(begin_pointer) { }

		template <bool other_const>
		constexpr Reverse_iterator(const Reverse_iterator<other_const>& other) noexcept : curr(other.curr), begin_ptr(other.begin_ptr) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD bool operator!=(const Reverse_iterator& other) const { return curr != other.curr; }

		constexpr _NODISCARD bool operator==(const Reverse_iterator& other) const { return curr == other.curr; }

		constexpr Reverse_iterator& operator++() {
			if (curr == begin_ptr)
				curr = nullptr;
			else
				--curr;
			return *this;
		}

		constexpr Reverse_iterator& operator--() {
			if (curr == nullptr)
				curr = begin_ptr;
			else
				++curr;
			return *this;
		}

		constexpr Reverse_iterator operator+(difference_type n) const {
			elements new_cursor = curr - n;
			if (new_cursor < begin_ptr)
				new_cursor = nullptr;
			return Reverse_iterator(new_cursor, begin_ptr);
		}

		constexpr Reverse_iterator operator-(difference_type n) const { return Reverse_iterator(curr + n, begin_ptr); }

		constexpr Reverse_iterator& operator+=(difference_type n) {
			elements new_cursor = curr - n;
			curr = (new_cursor < begin_ptr) ? nullptr : new_cursor;
			return *this;
		}

		constexpr Reverse_iterator& operator-=(difference_type n) {
			curr += n;
			return *this;
		}

		constexpr Reverse_iterator operator++(int) {
			Reverse_iterator tmp = *this;
			++(*this);
			return tmp;
		}

		constexpr Reverse_iterator operator--(int) {
			Reverse_iterator tmp = *this;
			--(*this);
			return tmp;
		}

		constexpr difference_type operator-(const Reverse_iterator& other) const { return static_cast<difference_type>(other.curr - curr); }

		constexpr _NODISCARD reference operator[](difference_type n) const { return *(curr - n); }

		constexpr _NODISCARD bool operator<(const Reverse_iterator& other) const {
			if (curr == other.curr)
				return false;
			if (curr == nullptr)
				return false;
			if (other.curr == nullptr)
				return true;
			return curr > other.curr;
		}

		constexpr _NODISCARD bool operator>(const Reverse_iterator& other) const { return other < *this; }

		constexpr _NODISCARD bool operator<=(const Reverse_iterator& other) const { return !(other < *this); }

		constexpr _NODISCARD bool operator>=(const Reverse_iterator& other) const { return !(*this < other); }

		friend constexpr Reverse_iterator operator+(difference_type step, const Reverse_iterator& it) { return it + step; }

		constexpr _NODISCARD reference operator*() const { return *curr; }

		constexpr _NODISCARD pointer operator->() const { return curr; }
	};


	using value_type = T;
	using allocator_type = Alloc;
	using iterator = Base_iterator<false>;
	using const_iterator = Base_iterator<true>;
	using reverse_iterator = Reverse_iterator<false>;
	using const_reverse_iterator = Reverse_iterator<true>;


	constexpr Vector() noexcept : t_alloc_() { }

	explicit Vector(const Alloc& alloc) noexcept : t_alloc_(alloc) { }

	explicit Vector(size_t count, const Alloc& alloc = Alloc()) : t_alloc_(alloc), v_size(count), v_capacity(count) {
		v_data = allocate(v_capacity);
		for (size_t i = 0; i < v_size; ++i)
			T_alloc_traits::construct(t_alloc_, v_data + i);
	}

	Vector(size_t count, const T& value, const Alloc& alloc = Alloc()) : t_alloc_(alloc), v_size(count), v_capacity(count) {
		v_data = allocate(v_capacity);
		for (size_t i = 0; i < v_size; ++i)
			T_alloc_traits::construct(t_alloc_, v_data + i, value);
	}

	Vector(std::initializer_list<T> init, const Alloc& alloc = Alloc()) : t_alloc_(alloc), v_size(init.size()), v_capacity(init.size()) {
		v_data = allocate(v_capacity);
		size_t i = 0;
		for (const auto& item : init) {
			T_alloc_traits::construct(t_alloc_, v_data + i, item);
			++i;
		}
	}

	Vector(const Vector& other) : t_alloc_(T_alloc_traits::select_on_container_copy_construction(other.t_alloc_)), v_size(other.v_size), v_capacity(other.v_capacity) {
		v_data = allocate(v_capacity);
		for (size_t i = 0; i < v_size; ++i)
			T_alloc_traits::construct(t_alloc_, v_data + i, other.v_data[i]);
	}

	Vector(const Vector& other, const Alloc& alloc) : t_alloc_(alloc), v_size(other.v_size), v_capacity(other.v_capacity) {
		v_data = allocate(v_capacity);
		for (size_t i = 0; i < v_size; ++i)
			T_alloc_traits::construct(t_alloc_, v_data + i, other.v_data[i]);
	}

	Vector(Vector&& other) noexcept : t_alloc_(std::move(other.t_alloc_)), v_data(other.v_data), v_size(other.v_size), v_capacity(other.v_capacity) {
		other.v_data = nullptr;
		other.v_size = 0;
		other.v_capacity = 0;
	}

	Vector(Vector&& other, const Alloc& alloc) : t_alloc_(alloc) {
		if (t_alloc_ == other.t_alloc_) {
			v_data = other.v_data;
			v_size = other.v_size;
			v_capacity = other.v_capacity;
			other.v_data = nullptr;
			other.v_size = 0;
			other.v_capacity = 0;
		}
		else {
			v_data = allocate(other.v_size);
			v_size = 0;
			v_capacity = other.v_size;
			for (size_t i = 0; i < other.v_size; ++i) {
				T_alloc_traits::construct(t_alloc_, v_data + i, std::move(other.v_data[i]));
				++v_size;
			}
		}
	}

	template <typename It, typename = std::enable_if_t<std::is_base_of_v<std::input_iterator_tag, typename std::iterator_traits<It>::iterator_category>>>
	Vector(It first, It last, const Alloc& alloc = Alloc()) : t_alloc_(alloc) {
		for (; first != last; ++first)
			emplace_back(*first);
	}


	~Vector() {
		clear();
		deallocate(v_data, v_capacity);
	}


	void push_back(const T& value) { emplace_back(value); }

	void push_back(T&& value) { emplace_back(std::move(value)); }

	void pop_back() {
		if (v_size > 0)
			T_alloc_traits::destroy(t_alloc_, v_data + --v_size);
	}

	void reserve(size_t new_cap) {
		if (new_cap > v_capacity)
			reallocate(new_cap);
	}

	void shrink_to_fit() {
		if (v_size < v_capacity) {
			if (v_size == 0) {
				deallocate(v_data, v_capacity);
				v_data = nullptr;
				v_capacity = 0;
			}
			else
				reallocate(v_size);
		}
	}

	void clear() noexcept {
		for (size_t i = 0; i < v_size; ++i)
			T_alloc_traits::destroy(t_alloc_, v_data + i);
		v_size = 0;
	}

	void resize(size_t new_size) {
		if (new_size < v_size) {
			for (size_t i = new_size; i < v_size; ++i)
				T_alloc_traits::destroy(t_alloc_, v_data + i);
			v_size = new_size;
		}
		else if (new_size > v_size) {
			if (new_size > v_capacity)
				reserve(new_size);
			for (; v_size < new_size; ++v_size)
				T_alloc_traits::construct(t_alloc_, v_data + v_size);
		}
	}

	void resize(size_t new_size, const T& value) {
		if (new_size < v_size) {
			for (size_t i = new_size; i < v_size; ++i)
				T_alloc_traits::destroy(t_alloc_, v_data + i);
			v_size = new_size;
		}
		else if (new_size > v_size) {
			if (new_size > v_capacity)
				reserve(new_size);
			for (; v_size < new_size; ++v_size)
				T_alloc_traits::construct(t_alloc_, v_data + v_size, value);
		}
	}

	_NODISCARD bool empty() const noexcept { return v_size == 0; }

	_NODISCARD size_t size() const noexcept { return v_size; }

	_NODISCARD size_t capacity() const noexcept { return v_capacity; }

	_NODISCARD T& front() { return v_data[0]; }

	_NODISCARD const T& front() const { return v_data[0]; }

	_NODISCARD T& back() { return v_data[v_size - 1]; }

	_NODISCARD const T& back() const { return v_data[v_size - 1]; }

	_NODISCARD T* data() noexcept { return v_data; }

	_NODISCARD const T* data() const noexcept { return v_data; }

	_NODISCARD T& at(size_t index) {
		if (index >= v_size)
			throw std::out_of_range("Vector index out of range");
		return v_data[index];
	}

	_NODISCARD const T& at(size_t index) const {
		if (index >= v_size)
			throw std::out_of_range("Vector index out of range");
		return v_data[index];
	}

	void swap(Vector& other) noexcept {
		if (T_alloc_traits::propagate_on_container_swap::value)
			std::swap(t_alloc_, other.t_alloc_);
		std::swap(v_data, other.v_data);
		std::swap(v_size, other.v_size);
		std::swap(v_capacity, other.v_capacity);
	}

	void assign(size_t count, const T& value) {
		clear();
		if (count > v_capacity)
			reserve(count);
		for (; v_size < count; ++v_size)
			T_alloc_traits::construct(t_alloc_, v_data + v_size, value);
	}

	template <typename InputIt>
	void assign(InputIt first, InputIt last) {
		clear();
		reserve(std::distance(first, last));
		for (; first != last; ++first)
			push_back(*first);
	}

	template <typename... Args>
	iterator emplace(const_iterator pos, Args&&... args) {
		size_t index = pos.curr - v_data;
		if (v_size >= v_capacity)
			reallocate(v_capacity == 0 ? 1 : v_capacity * 2);

		for (size_t i = v_size; i > index; --i) {
			T_alloc_traits::construct(t_alloc_, v_data + i, std::move(v_data[i - 1]));
			T_alloc_traits::destroy(t_alloc_, v_data + i - 1);
		}

		T_alloc_traits::construct(t_alloc_, v_data + index, std::forward<Args>(args)...);
		++v_size;
		return iterator(v_data + index);
	}

	template <typename... Args>
	T& emplace_back(Args&&... args) {
		if (v_size >= v_capacity)
			reallocate(v_capacity == 0 ? 1 : v_capacity * 2);
		T_alloc_traits::construct(t_alloc_, v_data + v_size, std::forward<Args>(args)...);
		return v_data[v_size++];
	}

	iterator erase(const_iterator pos) {
		size_t index = pos.curr - v_data;
		for (size_t i = index; i < v_size - 1; ++i)
			v_data[i] = std::move(v_data[i + 1]);
		T_alloc_traits::destroy(t_alloc_, v_data + --v_size);
		return iterator(v_data + index);
	}

	iterator insert(const_iterator pos, const T& value) { return emplace(pos, value); }

	iterator insert(const_iterator pos, T&& value) { return emplace(pos, std::move(value)); }

	void insert(const_iterator pos, size_t count, const T& value) {
		size_t index = pos.curr - v_data;
		size_t old_size = v_size;

		if (v_size + count > v_capacity)
			reallocate(v_capacity == 0 ? count : std::max(v_capacity * 2, v_size + count));

		v_size += count;

		for (size_t i = old_size; i > index; --i) {
			T_alloc_traits::construct(t_alloc_, v_data + i + count - 1, std::move(v_data[i - 1]));
			T_alloc_traits::destroy(t_alloc_, v_data + i - 1);
		}
		for (size_t i = 0; i < count; ++i)
			T_alloc_traits::construct(t_alloc_, v_data + index + i, value);
	}

	template <typename It>
	void insert(const_iterator pos, It first, It last) {
		size_t index = pos.curr - v_data;
		size_t count = std::distance(first, last);
		size_t old_size = v_size;

		if (v_size + count > v_capacity)
			reallocate(v_capacity == 0 ? count : std::max(v_capacity * 2, v_size + count));

		v_size += count;

		for (size_t i = old_size; i > index; --i) {
			T_alloc_traits::construct(t_alloc_, v_data + i + count - 1, std::move(v_data[i - 1]));
			T_alloc_traits::destroy(t_alloc_, v_data + i - 1);
		}
		size_t i = 0;
		for (auto it = first; it != last; ++it, ++i)
			T_alloc_traits::construct(t_alloc_, v_data + index + i, *it);
	}

	void insert(const_iterator pos, std::initializer_list<T> ilist) { insert(pos, ilist.begin(), ilist.end()); }

	Alloc get_allocator() const noexcept { return Alloc(t_alloc_); }


	Vector& operator=(const Vector& other) {
		if (this != &other) {
			if (T_alloc_traits::propagate_on_container_copy_assignment::value)
				t_alloc_ = other.t_alloc_;
			Vector temp(other, get_allocator());
			swap(temp);
		}
		return *this;
	}

	Vector& operator=(Vector&& other) noexcept {
		if (this != &other) {
			clear();
			deallocate(v_data, v_capacity);
			if (T_alloc_traits::propagate_on_container_move_assignment::value)
				t_alloc_ = std::move(other.t_alloc_);
			v_data = other.v_data;
			v_size = other.v_size;
			v_capacity = other.v_capacity;

			other.v_data = nullptr;
			other.v_size = 0;
			other.v_capacity = 0;
		}
		return *this;
	}

	_NODISCARD T& operator[](size_t index) { return v_data[index]; }

	_NODISCARD const T& operator[](size_t index) const { return v_data[index]; }

	bool operator==(const Vector& other) const {
		if (v_size != other.v_size)
			return false;
		for (size_t i = 0; i < v_size; ++i) {
			if (v_data[i] != other.v_data[i])
				return false;
		}
		return true;
	}

	bool operator!=(const Vector& other) const { return !(*this == other); }

	bool operator<(const Vector& other) const { return std::lexicographical_compare(begin(), end(), other.begin(), other.end()); }

	bool operator>(const Vector& other) const { return other < *this; }

	bool operator<=(const Vector& other) const { return !(*this > other); }

	bool operator>=(const Vector& other) const { return !(*this < other); }


	constexpr _NODISCARD iterator begin() noexcept { return iterator(v_data); }

	constexpr _NODISCARD iterator end() noexcept { return iterator(v_data + v_size); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return const_iterator(v_data); }

	constexpr _NODISCARD const_iterator end() const noexcept { return const_iterator(v_data + v_size); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return const_iterator(v_data); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return const_iterator(v_data + v_size); }

	constexpr _NODISCARD reverse_iterator rbegin() noexcept {
		if (v_size == 0)
			return rend();
		return reverse_iterator(v_data + v_size - 1, v_data);
	}

	constexpr _NODISCARD reverse_iterator rend() noexcept { return reverse_iterator(nullptr, v_data); }

	constexpr _NODISCARD const_reverse_iterator rbegin() const noexcept {
		if (v_size == 0)
			return rend();
		return const_reverse_iterator(v_data + v_size - 1, v_data);
	}

	constexpr _NODISCARD const_reverse_iterator rend() const noexcept { return const_reverse_iterator(nullptr, v_data); }

	constexpr _NODISCARD const_reverse_iterator crbegin() const noexcept {
		if (v_size == 0)
			return crend();
		return const_reverse_iterator(v_data + v_size - 1, v_data);
	}

	constexpr _NODISCARD const_reverse_iterator crend() const noexcept { return const_reverse_iterator(nullptr, v_data); }
};

template <typename Alloc>
class Vector<bool, Alloc> {
private:
	using Byte_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<uint8_t>;
	using Byte_alloc_traits = std::allocator_traits<Byte_alloc>;

	Byte_alloc byte_alloc_;
	uint8_t* v_data = nullptr;
	size_t v_size = 0;
	size_t v_capacity = 0;


	uint8_t* alloc_bytes(size_t bit_cap) {
		size_t byte_count = (bit_cap + 7) / 8;
		uint8_t* allocated_byte_ptr = Byte_alloc_traits::allocate(byte_alloc_, byte_count);
		std::memset(allocated_byte_ptr, 0, byte_count);
		return allocated_byte_ptr;
	}

	void free_bytes(uint8_t* allocated_byte_ptr, size_t bit_cap) noexcept {
		if (allocated_byte_ptr)
			Byte_alloc_traits::deallocate(byte_alloc_, allocated_byte_ptr, (bit_cap + 7) / 8);
	}


	class Bit_reference {
	private:
		uint8_t* byte_ptr;
		uint8_t mask;

	public:
		Bit_reference(uint8_t* ptr, uint8_t bit_mask) : byte_ptr(ptr), mask(bit_mask) { }


		operator bool() const { return (*byte_ptr & mask) != 0; }

		Bit_reference& operator=(bool value) {
			if (value)
				*byte_ptr |= mask;
			else
				*byte_ptr &= ~mask;
			return *this;
		}
	};

public:
	template <bool is_const>
	class Base_iterator {
		uint8_t* byte_ptr;
		uint8_t bit_idx;
		friend class Vector<bool, Alloc>;

	public:
		using iterator_category = std::random_access_iterator_tag;
		using value_type = bool;
		using difference_type = std::ptrdiff_t;
		using pointer = void;
		using reference = std::conditional_t<is_const, bool, Bit_reference>;


		constexpr Base_iterator() : byte_ptr(nullptr), bit_idx(0) { }

		constexpr Base_iterator(uint8_t* ptr, uint8_t bit_position) : byte_ptr(ptr), bit_idx(bit_position) { }

		template <bool other_const>
		constexpr Base_iterator(const Base_iterator<other_const>& other) noexcept : byte_ptr(other.byte_ptr), bit_idx(other.bit_idx) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD bool operator!=(const Base_iterator& other) const { return !(*this == other); }

		constexpr _NODISCARD bool operator==(const Base_iterator& other) const { return byte_ptr == other.byte_ptr && bit_idx == other.bit_idx; }

		constexpr Base_iterator& operator++() {
			if (++bit_idx == 8) {
				bit_idx = 0;
				++byte_ptr;
			}
			return *this;
		}

		constexpr Base_iterator& operator--() {
			if (bit_idx == 0) {
				bit_idx = 7;
				--byte_ptr;
			}
			else
				--bit_idx;
			return *this;
		}

		constexpr Base_iterator operator+(difference_type step) const {
			difference_type total_bits = static_cast<difference_type>(bit_idx) + step;
			uint8_t* adjusted_byte_ptr = byte_ptr + (total_bits >= 0 ? total_bits / 8 : (total_bits - 7) / 8);
			uint8_t adjusted_bit_index = static_cast<uint8_t>((total_bits % 8 + 8) % 8);
			return Base_iterator(adjusted_byte_ptr, adjusted_bit_index);
		}

		constexpr Base_iterator operator-(difference_type step) const { return *this + (-step); }

		constexpr _NODISCARD reference operator*() const { return Bit_reference(byte_ptr, static_cast<uint8_t>(1 << bit_idx)); }
	};

	template <bool is_const>
	class Reverse_iterator {
		uint8_t* byte_ptr;
		uint8_t bit_idx;
		friend class Vector<bool, Alloc>;

	public:
		using iterator_category = std::random_access_iterator_tag;
		using value_type = bool;
		using difference_type = std::ptrdiff_t;
		using pointer = void;
		using reference = std::conditional_t<is_const, bool, Bit_reference>;


		constexpr Reverse_iterator() : byte_ptr(nullptr), bit_idx(0) { }

		constexpr Reverse_iterator(uint8_t* ptr, uint8_t bit_position) : byte_ptr(ptr), bit_idx(bit_position) { }

		template <bool other_const>
		constexpr Reverse_iterator(const Reverse_iterator<other_const>& other) noexcept : byte_ptr(other.byte_ptr), bit_idx(other.bit_idx) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD bool operator!=(const Reverse_iterator& other) const { return !(*this == other); }

		constexpr _NODISCARD bool operator==(const Reverse_iterator& other) const { return byte_ptr == other.byte_ptr && bit_idx == other.bit_idx; }

		constexpr Reverse_iterator& operator++() {
			if (bit_idx == 0) {
				bit_idx = 7;
				--byte_ptr;
			}
			else
				--bit_idx;
			return *this;
		}

		constexpr Reverse_iterator& operator--() {
			if (++bit_idx == 8) {
				bit_idx = 0;
				++byte_ptr;
			}
			return *this;
		}

		constexpr Reverse_iterator operator+(difference_type step) const {
			difference_type total_bits = static_cast<difference_type>(bit_idx) - step;
			uint8_t* adjusted_byte_ptr = byte_ptr + (total_bits >= 0 ? total_bits / 8 : (total_bits - 7) / 8);
			uint8_t adjusted_bit_index = static_cast<uint8_t>((total_bits % 8 + 8) % 8);
			return Reverse_iterator(adjusted_byte_ptr, adjusted_bit_index);
		}

		constexpr Reverse_iterator operator-(difference_type step) const { return *this + (-step); }

		constexpr _NODISCARD reference operator*() const { return Bit_reference(byte_ptr, static_cast<uint8_t>(1 << bit_idx)); }
	};


	using value_type = bool;
	using allocator_type = Alloc;
	using iterator = Base_iterator<false>;
	using const_iterator = Base_iterator<true>;
	using reverse_iterator = Reverse_iterator<false>;
	using const_reverse_iterator = Reverse_iterator<true>;


	Vector() = default;

	explicit Vector(const Alloc& alloc) : byte_alloc_(alloc) { }

	Vector(const Vector& other) : byte_alloc_(Byte_alloc_traits::select_on_container_copy_construction(other.byte_alloc_)), v_size(other.v_size), v_capacity(other.v_capacity) {
		if (v_capacity) {
			size_t byte_count = (v_capacity + 7) / 8;
			v_data = Byte_alloc_traits::allocate(byte_alloc_, byte_count);
			std::memcpy(v_data, other.v_data, byte_count);
		}
	}

	Vector(Vector&& other) noexcept : byte_alloc_(std::move(other.byte_alloc_)), v_data(other.v_data), v_size(other.v_size), v_capacity(other.v_capacity) {
		other.v_data = nullptr;
		other.v_size = 0;
		other.v_capacity = 0;
	}


	~Vector() { free_bytes(v_data, v_capacity); }


	void push_back(bool value) {
		if (v_size >= v_capacity) {
			size_t new_cap = (v_capacity == 0) ? 8 : v_capacity * 2;
			uint8_t* new_block = alloc_bytes(new_cap);
			if (v_data) {
				std::memcpy(new_block, v_data, (v_size + 7) / 8);
				free_bytes(v_data, v_capacity);
			}
			v_data = new_block;
			v_capacity = new_cap;
		}

		size_t byte_idx = v_size / 8;
		size_t bit_idx = v_size % 8;
		if (value)
			v_data[byte_idx] |= (1 << bit_idx);
		else
			v_data[byte_idx] &= ~(1 << bit_idx);

		++v_size;
	}

	constexpr _NODISCARD size_t size() const noexcept { return v_size; }

	constexpr _NODISCARD bool empty() const noexcept { return v_size == 0; }

	constexpr _NODISCARD size_t capacity() const noexcept { return v_capacity; }

	void clear() noexcept { v_size = 0; }

	void flip() noexcept {
		size_t bytes = v_size / 8;
		for (size_t i = 0; i < bytes; ++i)
			v_data[i] = ~v_data[i];
		if (v_size % 8 != 0) {
			uint8_t mask = (1 << (v_size % 8)) - 1;
			v_data[bytes] ^= mask;
		}
	}

	_NODISCARD bool front() const {
		if (empty())
			throw std::runtime_error("Vector<bool> is empty");
		return (*this)[0];
	}

	_NODISCARD bool back() const {
		if (empty())
			throw std::runtime_error("Vector<bool> is empty");
		return (*this)[v_size - 1];
	}

	_NODISCARD uint8_t* data() noexcept { return v_data; }

	_NODISCARD const uint8_t* data() const noexcept { return v_data; }

	constexpr _NODISCARD size_t max_size() const noexcept { return std::numeric_limits<size_t>::max(); }

	void reserve(size_t new_cap) {
		if (new_cap <= v_capacity)
			return;
		uint8_t* new_block = alloc_bytes(new_cap);
		if (v_data) {
			std::memcpy(new_block, v_data, (v_size + 7) / 8);
			free_bytes(v_data, v_capacity);
		}
		v_data = new_block;
		v_capacity = new_cap;
	}

	void assign(size_t count, bool value) {
		clear();
		if (count == 0) {
			free_bytes(v_data, v_capacity);
			v_data = nullptr;
			v_capacity = 0;
			return;
		}
		reserve(count);

		size_t byte_count = (count + 7) / 8;
		std::memset(v_data, 0, byte_count);

		if (value) {
			for (size_t i = 0; i < byte_count; ++i)
				v_data[i] = 0xFF;
			if (count % 8 != 0) {
				uint8_t mask = (1 << (count % 8)) - 1;
				v_data[byte_count - 1] &= mask;
			}
		}
		v_size = count;
	}

	void swap(Vector& other) noexcept {
		if (Byte_alloc_traits::propagate_on_container_swap::value)
			std::swap(byte_alloc_, other.byte_alloc_);
		std::swap(v_data, other.v_data);
		std::swap(v_size, other.v_size);
		std::swap(v_capacity, other.v_capacity);
	}

	void resize(size_t new_size) {
		if (new_size < v_size)
			v_size = new_size;
		else if (new_size > v_size) {
			if (new_size > v_capacity)
				reserve(new_size);
			v_size = new_size;
		}
	}

	void shrink_to_fit() {
		size_t current_byte_cap = (v_capacity + 7) / 8;
		size_t required_byte_cap = (v_size + 7) / 8;

		if (required_byte_cap < current_byte_cap) {
			if (v_size == 0) {
				free_bytes(v_data, v_capacity);
				v_data = nullptr;
				v_capacity = 0;
			}
			else {
				uint8_t* new_block = Byte_alloc_traits::allocate(byte_alloc_, required_byte_cap);
				std::memcpy(new_block, v_data, required_byte_cap);
				free_bytes(v_data, v_capacity);
				v_data = new_block;
				v_capacity = v_size;
			}
		}
	}

	_NODISCARD bool at(size_t index) const {
		if (index >= v_size)
			throw std::out_of_range("Vector<bool> index out of range");
		return (*this)[index];
	}

	Alloc get_allocator() const noexcept { return Alloc(byte_alloc_); }


	Bit_reference operator[](size_t index) { return Bit_reference(&v_data[index / 8], static_cast<uint8_t>(1 << (index % 8))); }

	constexpr bool operator[](size_t index) const { return (v_data[index / 8] & (1 << (index % 8))) != 0; }

	Vector& operator=(const Vector& other) {
		if (this != &other) {
			if (Byte_alloc_traits::propagate_on_container_copy_assignment::value)
				byte_alloc_ = other.byte_alloc_;
			Vector temp(other, get_allocator());
			swap(temp);
		}
		return *this;
	}

	Vector& operator=(Vector&& other) noexcept {
		if (this != &other) {
			free_bytes(v_data, v_capacity);
			if (Byte_alloc_traits::propagate_on_container_move_assignment::value)
				byte_alloc_ = std::move(other.byte_alloc_);
			v_data = other.v_data;
			v_size = other.v_size;
			v_capacity = other.v_capacity;
			other.v_data = nullptr;
			other.v_size = 0;
			other.v_capacity = 0;
		}
		return *this;
	}


	constexpr _NODISCARD iterator begin() noexcept { return iterator(v_data, 0); }

	constexpr _NODISCARD iterator end() noexcept { return iterator(v_data + v_size / 8, v_size % 8); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return const_iterator(v_data, 0); }

	constexpr _NODISCARD const_iterator end() const noexcept { return const_iterator(v_data + v_size / 8, v_size % 8); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return const_iterator(v_data, 0); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return const_iterator(v_data + v_size / 8, v_size % 8); }

	constexpr _NODISCARD reverse_iterator rbegin() noexcept {
		if (empty())
			return rend();
		return reverse_iterator(v_data + (v_size - 1) / 8, (v_size - 1) % 8);
	}

	constexpr _NODISCARD reverse_iterator rend() noexcept { return reverse_iterator(v_data, 0); }

	constexpr _NODISCARD const_reverse_iterator rbegin() const noexcept {
		if (empty())
			return rend();
		return const_reverse_iterator(v_data + (v_size - 1) / 8, (v_size - 1) % 8);
	}

	constexpr _NODISCARD const_reverse_iterator rend() const noexcept { return const_reverse_iterator(v_data, 0); }

	constexpr _NODISCARD const_reverse_iterator crbegin() const noexcept {
		if (empty())
			return rend();
		return const_reverse_iterator(v_data + (v_size - 1) / 8, (v_size - 1) % 8);
	}

	constexpr _NODISCARD const_reverse_iterator crend() const noexcept { return const_reverse_iterator(v_data, 0); }
};


// === Map ===

template <typename Key, typename T, typename Compare = std::less<Key>, typename Alloc = std::allocator<std::pair<const Key, T>>>
class Map {
public:
	using key_type = Key;
	using mapped_type = T;
	using value_type = std::pair<const Key, T>;
	using reference = value_type&;
	using const_reference = const value_type&;
	using allocator_type = Alloc;

private:
	struct Compare_by_key {
		Compare key_comp;


		bool operator()(const value_type& left, const value_type& right) const { return key_comp(left.first, right.first); }
	};


	using Tree_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<value_type>;
	Binary_tree<value_type, Compare_by_key, Tree_alloc> tree;

public:
	using iterator = typename decltype(tree)::iterator;
	using const_iterator = typename decltype(tree)::const_iterator;
	using reverse_iterator = typename decltype(tree)::reverse_iterator;
	using const_reverse_iterator = typename decltype(tree)::const_reverse_iterator;


	Map() : tree(Compare_by_key{Compare{}}) { }

	explicit Map(const Alloc& alloc) : tree(Compare_by_key{Compare{}}, Tree_alloc(alloc)) { }

	Map(std::initializer_list<value_type> ilist, const Alloc& alloc = Alloc()) : tree(Compare_by_key{Compare{}}, Tree_alloc(alloc)) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename It>
	Map(It first, It last, const Alloc& alloc = Alloc()) : tree(Compare_by_key{Compare{}}, Tree_alloc(alloc)) {
		for (; first != last; ++first)
			insert(*first);
	}

	Map(const Map& other) : tree(other.tree) { }

	Map(const Map& other, const Alloc& alloc) : tree(other.tree) { (void)alloc; }

	Map(Map&& other) : tree(std::move(other.tree)) { }

	Map(Map&& other, const Alloc& alloc) : tree(std::move(other.tree)) { (void)alloc; }


	void clear() noexcept { tree.clear(); }

	bool empty() const noexcept { return tree.empty(); }

	size_t size() const noexcept { return tree.size(); }

	size_t max_size() const noexcept { return tree.max_size(); }

	size_t erase(const Key& key) {
		auto it = find(key);
		if (it != end()) {
			tree.erase(it);
			return 1;
		}
		return 0;
	}

	iterator erase(iterator pos) { return tree.erase(pos); }

	iterator erase(const_iterator pos) { return tree.erase(pos); }

	iterator erase(const_iterator first, const_iterator last) {
		while (first != last)
			first = erase(first);
		return tree.end();
	}

	iterator find(const Key& key) { return tree.find(value_type(key, T{})); }

	const_iterator find(const Key& key) const { return tree.find(value_type(key, T{})); }

	size_t count(const Key& key) const { return find(key) != end() ? 1 : 0; }

	bool contains(const Key& key) const { return find(key) != end(); }

	auto equal_range(const Key& key) const { return tree.equal_range(value_type(key, T{})); }

	T& at(const Key& key) {
		auto it = find(key);
		if (it == end())
			throw std::out_of_range("Map : key not found");
		return it->second;
	}

	const T& at(const Key& key) const {
		auto it = find(key);
		if (it == end())
			throw std::out_of_range("Map : key not found");
		return it->second;
	}

	iterator lower_bound(const Key& key) { return tree.lower_bound(value_type(key, T{})); }

	const_iterator lower_bound(const Key& key) const { return tree.lower_bound(value_type(key, T{})); }

	iterator upper_bound(const Key& key) { return tree.upper_bound(value_type(key, T{})); }

	const_iterator upper_bound(const Key& key) const { return tree.upper_bound(value_type(key, T{})); }

	void swap(Map& other) noexcept { tree.swap(other.tree); }

	std::pair<iterator, bool> insert(const value_type& value) { return tree.insert_unique(value); }

	std::pair<iterator, bool> insert(value_type&& value) { return tree.insert_unique(std::move(value)); }

	iterator insert(const_iterator hint, const value_type& value) { return tree.insert(hint, value); }

	iterator insert(const_iterator hint, value_type&& value) { return tree.insert(hint, std::move(value)); }

	template <typename It>
	void insert(It first, It last) {
		for (; first != last; ++first)
			insert(*first);
	}

	void insert(std::initializer_list<value_type> ilist) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename... Args>
	std::pair<iterator, bool> emplace(Args&&... args) {
		return tree.insert_unique(value_type(std::forward<Args>(args)...));
	}

	template <typename... Args>
	iterator emplace_hint(const_iterator hint, Args&&... args) {
		return tree.insert(hint, value_type(std::forward<Args>(args)...));
	}

	template <typename M>
	std::pair<iterator, bool> insert_or_assign(const Key& key, M&& obj) {
		auto it = find(key);
		if (it != end()) {
			it->second = std::forward<M>(obj);
			return {it, false};
		}
		return tree.insert_unique(value_type(key, std::forward<M>(obj)));
	}

	template <typename... Args>
	std::pair<iterator, bool> try_emplace(const Key& key, Args&&... args) {
		auto it = find(key);
		if (it != end())
			return {it, false};

		return tree.insert_unique(value_type(key, std::forward<Args>(args)...));
	}


	class Node_handle {
	private:
		typename decltype(tree)::Node* ptr = nullptr;
		typename decltype(tree)::Node_alloc alloc;
		friend class Map<Key, T, Compare, Alloc>;


		Node_handle(typename decltype(tree)::Node* raw_node_ptr, typename decltype(tree)::Node_alloc node_allocator) noexcept : ptr(raw_node_ptr), alloc(std::move(node_allocator)) { }

	public:
		Node_handle() = default;

		Node_handle(const Node_handle&) = delete;

		Node_handle(Node_handle&& other) noexcept : ptr(other.ptr), alloc(std::move(other.alloc)) { other.ptr = nullptr; }


		~Node_handle() {
			if (ptr) {
				std::allocator_traits<decltype(alloc)>::destroy(alloc, ptr);
				std::allocator_traits<decltype(alloc)>::deallocate(alloc, ptr, 1);
			}
		}


		value_type& value() const { return ptr->data; }

		const Key& key() const { return ptr->data.first; }


		Node_handle& operator=(const Node_handle&) = delete;

		Node_handle& operator=(Node_handle&& other) noexcept {
			if (this != &other) {
				if (ptr) {
					std::allocator_traits<decltype(alloc)>::destroy(alloc, ptr);
					std::allocator_traits<decltype(alloc)>::deallocate(alloc, ptr, 1);
				}
				ptr = other.ptr;
				alloc = std::move(other.alloc);
				other.ptr = nullptr;
			}
			return *this;
		}

		explicit operator bool() const { return ptr != nullptr; }
	};


	Node_handle extract(const Key& key) {
		auto it = find(key);
		if (it == end())
			return {};
		auto node = tree.detach_node(it);
		return Node_handle{node, tree.node_alloc_};
	}

	Node_handle extract(const_iterator pos) {
		if (pos == end())
			return {};
		auto node = tree.detach_node(pos);
		return Node_handle{node, tree.node_alloc_};
	}

	std::pair<iterator, bool> insert(Node_handle&& node_handle) {
		if (!node_handle)
			return {end(), false};

		auto it = find(node_handle.key());
		if (it != end())
			return {it, false};

		auto node_ptr = node_handle.ptr;
		node_handle.ptr = nullptr;

		tree.attach_node(node_ptr);
		return {iterator(node_ptr, &tree.root), true};
	}

	void merge(Map& other) {
		auto it = other.begin();
		while (it != other.end()) {
			auto next = std::next(it);

			Node_handle handle = other.extract(it);
			auto [ins_it, inserted] = insert(std::move(handle));
			if (!inserted)
				other.insert(std::move(handle));
			it = next;
		}
	}

	Alloc get_allocator() const noexcept { return Alloc(tree.get_allocator()); }


	T& operator[](const Key& key) {
		auto result = tree.insert_unique(value_type(key, T{}));
		return result.first->second;
	}

	T& operator[](Key&& key) {
		auto result = tree.insert_unique(value_type(std::move(key), T{}));
		return result.first->second;
	}

	bool operator==(const Map& other) const { return tree == other.tree; }

	bool operator!=(const Map& other) const { return !(*this == other); }

	bool operator<(const Map& other) const { return std::lexicographical_compare(begin(), end(), other.begin(), other.end()); }

	bool operator<=(const Map& other) const { return !(other < *this); }

	bool operator>(const Map& other) const { return other < *this; }

	bool operator>=(const Map& other) const { return !(*this < other); }

	Map& operator=(const Map& other) {
		if (this != &other) {
			Map temp(other);
			swap(temp);
		}
		return *this;
	}

	Map& operator=(Map&& other) noexcept {
		if (this != &other) {
			clear();
			tree = std::move(other.tree);
		}
		return *this;
	}

	Map& operator=(std::initializer_list<value_type> ilist) {
		clear();
		for (const auto& item : ilist)
			insert(item);
		return *this;
	}


	constexpr _NODISCARD iterator begin() noexcept { return tree.begin(); }

	constexpr _NODISCARD iterator end() noexcept { return tree.end(); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return tree.begin(); }

	constexpr _NODISCARD const_iterator end() const noexcept { return tree.end(); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return tree.cbegin(); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return tree.cend(); }

	constexpr _NODISCARD reverse_iterator rbegin() noexcept { return tree.rbegin(); }

	constexpr _NODISCARD reverse_iterator rend() noexcept { return tree.rend(); }

	constexpr _NODISCARD const_reverse_iterator rbegin() const noexcept { return tree.rbegin(); }

	constexpr _NODISCARD const_reverse_iterator rend() const noexcept { return tree.rend(); }

	constexpr _NODISCARD const_reverse_iterator crbegin() const noexcept { return tree.crbegin(); }

	constexpr _NODISCARD const_reverse_iterator crend() const noexcept { return tree.crend(); }
};

template <typename Key, typename T, typename Compare = std::less<Key>, typename Alloc = std::allocator<std::pair<const Key, T>>>
class Multimap {
public:
	using key_type = Key;
	using mapped_type = T;
	using value_type = std::pair<const Key, T>;
	using reference = value_type&;
	using const_reference = const value_type&;
	using allocator_type = Alloc;

private:
	struct Compare_by_key {
		Compare key_comp;


		bool operator()(const value_type& left, const value_type& right) const { return key_comp(left.first, right.first); }
	};


	using Tree_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<value_type>;
	Binary_tree<value_type, Compare_by_key, Tree_alloc> tree;

public:
	using iterator = typename decltype(tree)::iterator;
	using const_iterator = typename decltype(tree)::const_iterator;
	using reverse_iterator = typename decltype(tree)::reverse_iterator;
	using const_reverse_iterator = typename decltype(tree)::const_reverse_iterator;


	Multimap() : tree(Compare_by_key{Compare{}}) { }

	explicit Multimap(const Alloc& alloc) : tree(Compare_by_key{Compare{}}, alloc) { }

	Multimap(std::initializer_list<value_type> ilist, const Alloc& alloc = Alloc()) : tree(Compare_by_key{Compare{}}, alloc) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename It>
	Multimap(It first, It last, const Alloc& alloc = Alloc()) : tree(Compare_by_key{Compare{}}, alloc) {
		for (; first != last; ++first)
			insert(*first);
	}

	Multimap(const Multimap& other) : tree(other.tree) { }

	Multimap(const Multimap& other, const Alloc& alloc) : tree(Compare_by_key{Compare{}}, alloc) {
		for (const auto& item : other)
			insert(item);
	}

	Multimap(Multimap&& other) : tree(std::move(other.tree)) { }

	Multimap(Multimap&& other, const Alloc& alloc) : tree(Compare_by_key{Compare{}}, alloc) {
		for (auto& item : other)
			insert(std::move(item));
		other.clear();
	}


	void clear() noexcept { tree.clear(); }

	bool empty() const noexcept { return tree.empty(); }

	size_t size() const noexcept { return tree.size(); }

	size_t max_size() const noexcept { return tree.max_size(); }

	size_t erase(const Key& key) {
		auto range = equal_range(key);
		size_t count = 0;
		for (auto it = range.first; it != range.second;) {
			it = erase(it);
			++count;
		}
		return count;
	}

	iterator erase(iterator pos) { return tree.erase(pos); }

	iterator erase(const_iterator pos) { return tree.erase(pos); }

	iterator erase(const_iterator first, const_iterator last) {
		while (first != last)
			first = erase(first);
		return tree.end();
	}

	iterator find(const Key& key) { return tree.find(value_type(key, T{})); }

	const_iterator find(const Key& key) const { return tree.find(value_type(key, T{})); }

	size_t count(const Key& key) const {
		auto range = equal_range(key);
		size_t element_count = 0;
		for (auto it = range.first; it != range.second; ++it)
			++element_count;
		return element_count;
	}

	bool contains(const Key& key) const { return find(key) != end(); }

	auto equal_range(const Key& key) const { return tree.equal_range(value_type(key, T{})); }

	iterator lower_bound(const Key& key) { return tree.lower_bound(value_type(key, T{})); }

	const_iterator lower_bound(const Key& key) const { return tree.lower_bound(value_type(key, T{})); }

	iterator upper_bound(const Key& key) { return tree.upper_bound(value_type(key, T{})); }

	const_iterator upper_bound(const Key& key) const { return tree.upper_bound(value_type(key, T{})); }

	void swap(Multimap& other) noexcept { tree.swap(other.tree); }

	iterator insert(const value_type& value) { return tree.insert_multi(value); }

	iterator insert(value_type&& value) { return tree.insert_multi(std::move(value)); }

	iterator insert(const_iterator hint, const value_type& value) { return tree.insert_multi(value); }

	iterator insert(const_iterator hint, value_type&& value) { return tree.insert_multi(std::move(value)); }

	template <typename It>
	void insert(It first, It last) {
		for (; first != last; ++first)
			insert(*first);
	}

	void insert(std::initializer_list<value_type> ilist) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename... Args>
	iterator emplace(Args&&... args) {
		return tree.insert_multi(value_type(std::forward<Args>(args)...));
	}

	template <typename... Args>
	iterator emplace_hint(const_iterator hint, Args&&... args) {
		return tree.insert_multi(value_type(std::forward<Args>(args)...));
	}


	class Node_handle {
	private:
		typename decltype(tree)::Node* ptr = nullptr;
		typename decltype(tree)::Node_alloc alloc;
		friend class Multimap<Key, T, Compare, Alloc>;


		Node_handle(typename decltype(tree)::Node* raw_node_ptr, typename decltype(tree)::Node_alloc node_allocator) noexcept : ptr(raw_node_ptr), alloc(std::move(node_allocator)) { }

	public:
		Node_handle() = default;

		Node_handle(const Node_handle&) = delete;

		Node_handle(Node_handle&& other) noexcept : ptr(other.ptr), alloc(std::move(other.alloc)) { other.ptr = nullptr; }


		~Node_handle() {
			if (ptr) {
				std::allocator_traits<decltype(alloc)>::destroy(alloc, ptr);
				std::allocator_traits<decltype(alloc)>::deallocate(alloc, ptr, 1);
			}
		}


		value_type& value() const { return ptr->data; }

		const Key& key() const { return ptr->data.first; }


		Node_handle& operator=(const Node_handle&) = delete;

		Node_handle& operator=(Node_handle&& other) noexcept {
			if (this != &other) {
				if (ptr) {
					std::allocator_traits<decltype(alloc)>::destroy(alloc, ptr);
					std::allocator_traits<decltype(alloc)>::deallocate(alloc, ptr, 1);
				}
				ptr = other.ptr;
				alloc = std::move(other.alloc);
				other.ptr = nullptr;
			}
			return *this;
		}

		explicit operator bool() const { return ptr != nullptr; }
	};


	Node_handle extract(const Key& key) {
		auto it = find(key);
		if (it == end())
			return {};
		auto node = tree.detach_node(it);
		return Node_handle{node, tree.node_alloc_};
	}

	Node_handle extract(const_iterator pos) {
		if (pos == end())
			return {};
		auto node = tree.detach_node(pos);
		return Node_handle{node, tree.node_alloc_};
	}

	iterator insert(Node_handle&& node_handle) {
		if (!node_handle)
			return end();

		auto node_ptr = node_handle.ptr;
		node_handle.ptr = nullptr;

		tree.attach_node(node_ptr);
		return iterator(node_ptr, &tree.root);
	}

	void merge(Multimap& other) {
		auto it = other.begin();
		while (it != other.end()) {
			auto next = std::next(it);

			insert(other.extract(it));
			it = next;
		}
	}

	Alloc get_allocator() const noexcept { return Alloc(tree.get_allocator()); }


	bool operator==(const Multimap& other) const { return tree == other.tree; }

	bool operator!=(const Multimap& other) const { return !(*this == other); }

	bool operator<(const Multimap& other) const { return std::lexicographical_compare(begin(), end(), other.begin(), other.end()); }

	bool operator<=(const Multimap& other) const { return !(other < *this); }

	bool operator>(const Multimap& other) const { return other < *this; }

	bool operator>=(const Multimap& other) const { return !(*this < other); }

	Multimap& operator=(const Multimap& other) {
		if (this != &other) {
			Multimap temp(other);
			swap(temp);
		}
		return *this;
	}

	Multimap& operator=(Multimap&& other) noexcept {
		if (this != &other) {
			clear();
			tree = std::move(other.tree);
		}
		return *this;
	}

	Multimap& operator=(std::initializer_list<value_type> ilist) {
		clear();
		for (const auto& item : ilist)
			insert(item);
		return *this;
	}


	constexpr _NODISCARD iterator begin() noexcept { return tree.begin(); }

	constexpr _NODISCARD iterator end() noexcept { return tree.end(); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return tree.begin(); }

	constexpr _NODISCARD const_iterator end() const noexcept { return tree.end(); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return tree.cbegin(); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return tree.cend(); }

	constexpr _NODISCARD reverse_iterator rbegin() noexcept { return tree.rbegin(); }

	constexpr _NODISCARD reverse_iterator rend() noexcept { return tree.rend(); }

	constexpr _NODISCARD const_reverse_iterator rbegin() const noexcept { return tree.rbegin(); }

	constexpr _NODISCARD const_reverse_iterator rend() const noexcept { return tree.rend(); }

	constexpr _NODISCARD const_reverse_iterator crbegin() const noexcept { return tree.crbegin(); }

	constexpr _NODISCARD const_reverse_iterator crend() const noexcept { return tree.crend(); }
};

template <typename Key, typename T, typename Compare, typename Alloc>
void swap(Map<Key, T, Compare, Alloc>& first, Map<Key, T, Compare, Alloc>& second) noexcept {
	first.swap(second);
}

template <typename Key, typename T, typename Compare, typename Alloc>
void swap(Multimap<Key, T, Compare, Alloc>& first, Multimap<Key, T, Compare, Alloc>& second) noexcept {
	first.swap(second);
}


// === Set ===

template <typename Key, typename Compare = std::less<Key>, typename Alloc = std::allocator<Key>>
class Set {
public:
	using key_type = Key;
	using value_type = Key;
	using reference = value_type&;
	using const_reference = const value_type&;
	using size_type = size_t;
	using allocator_type = Alloc;

private:
	using Tree_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<value_type>;
	Binary_tree<value_type, Compare, Tree_alloc> tree;

public:
	using iterator = typename decltype(tree)::iterator;
	using const_iterator = typename decltype(tree)::const_iterator;
	using reverse_iterator = typename decltype(tree)::reverse_iterator;
	using const_reverse_iterator = typename decltype(tree)::const_reverse_iterator;
	using key_compare = Compare;
	using value_compare = Compare;


	Set() : tree(Compare{}) { }

	explicit Set(const Alloc& alloc) : tree(Compare{}, alloc) { }

	Set(std::initializer_list<value_type> ilist, const Alloc& alloc = Alloc()) : tree(Compare{}, alloc) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename It>
	Set(It first, It last, const Alloc& alloc = Alloc()) : tree(Compare{}, alloc) {
		for (; first != last; ++first)
			insert(*first);
	}

	Set(const Set& other) : tree(other.tree) { }

	Set(const Set& other, const Alloc& alloc) : tree(other.tree) { (void)alloc; }

	Set(Set&& other) : tree(std::move(other.tree)) { }

	Set(Set&& other, const Alloc& alloc) : tree(std::move(other.tree)) { (void)alloc; }


	void clear() noexcept { tree.clear(); }

	bool empty() const noexcept { return tree.empty(); }

	size_t size() const noexcept { return tree.size(); }

	size_t max_size() const noexcept { return tree.max_size(); }

	size_t erase(const Key& key) {
		auto it = find(key);
		if (it != end()) {
			tree.erase(it);
			return 1;
		}
		return 0;
	}

	iterator erase(iterator pos) { return tree.erase(pos); }

	iterator erase(const_iterator pos) { return tree.erase(pos); }

	iterator erase(const_iterator first, const_iterator last) {
		while (first != last)
			first = erase(first);
		return tree.end();
	}

	iterator find(const Key& key) { return tree.find(key); }

	const_iterator find(const Key& key) const { return tree.find(key); }

	size_t count(const Key& key) const { return tree.contains(key) ? 1 : 0; }

	bool contains(const Key& key) const { return tree.contains(key); }

	auto equal_range(const Key& key) const { return tree.equal_range(key); }

	iterator lower_bound(const Key& key) { return tree.lower_bound(key); }

	const_iterator lower_bound(const Key& key) const { return tree.lower_bound(key); }

	iterator upper_bound(const Key& key) { return tree.upper_bound(key); }

	const_iterator upper_bound(const Key& key) const { return tree.upper_bound(key); }

	void swap(Set& other) noexcept { tree.swap(other.tree); }

	std::pair<iterator, bool> insert(const value_type& value) { return tree.insert_unique(value); }

	std::pair<iterator, bool> insert(value_type&& value) { return tree.insert_unique(std::move(value)); }

	iterator insert(const_iterator hint, const value_type& value) { return tree.insert(hint, value); }

	iterator insert(const_iterator hint, value_type&& value) { return tree.insert(hint, std::move(value)); }

	template <typename It>
	void insert(It first, It last) {
		for (; first != last; ++first)
			insert(*first);
	}

	void insert(std::initializer_list<value_type> ilist) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename... Args>
	std::pair<iterator, bool> emplace(Args&&... args) {
		return tree.insert_unique(value_type(std::forward<Args>(args)...));
	}

	template <typename... Args>
	iterator emplace_hint(const_iterator hint, Args&&... args) {
		return tree.insert(hint, value_type(std::forward<Args>(args)...));
	}

	key_compare key_comp() const { return tree.key_comp(); }

	value_compare value_comp() const { return tree.value_comp(); }


	class Node_handle {
	private:
		typename decltype(tree)::Node* ptr = nullptr;
		typename decltype(tree)::Node_alloc alloc;
		friend class Set<Key, Compare, Alloc>;


		Node_handle(typename decltype(tree)::Node* raw_node_ptr, typename decltype(tree)::Node_alloc node_allocator) noexcept : ptr(raw_node_ptr), alloc(std::move(node_allocator)) { }

	public:
		Node_handle() = default;

		Node_handle(const Node_handle&) = delete;

		Node_handle(Node_handle&& other) noexcept : ptr(other.ptr), alloc(std::move(other.alloc)) { other.ptr = nullptr; }


		~Node_handle() {
			if (ptr) {
				std::allocator_traits<decltype(alloc)>::destroy(alloc, ptr);
				std::allocator_traits<decltype(alloc)>::deallocate(alloc, ptr, 1);
			}
		}


		value_type& value() const { return ptr->data; }

		const Key& key() const { return ptr->data; }


		Node_handle& operator=(const Node_handle&) = delete;

		Node_handle& operator=(Node_handle&& other) noexcept {
			if (this != &other) {
				if (ptr) {
					std::allocator_traits<decltype(alloc)>::destroy(alloc, ptr);
					std::allocator_traits<decltype(alloc)>::deallocate(alloc, ptr, 1);
				}
				ptr = other.ptr;
				alloc = std::move(other.alloc);
				other.ptr = nullptr;
			}
			return *this;
		}

		explicit operator bool() const { return ptr != nullptr; }
	};


	Node_handle extract(const Key& key) {
		auto it = find(key);
		if (it == end())
			return {};
		auto node = tree.detach_node(it);
		return Node_handle{node, tree.node_alloc_};
	}

	Node_handle extract(const_iterator pos) {
		if (pos == end())
			return {};
		auto node = tree.detach_node(pos);
		return Node_handle{node, tree.node_alloc_};
	}

	std::pair<iterator, bool> insert(Node_handle&& node_handle) {
		if (!node_handle)
			return {end(), false};

		auto it = find(node_handle.key());
		if (it != end())
			return {it, false};

		auto node_ptr = node_handle.ptr;
		node_handle.ptr = nullptr;

		tree.attach_node(node_ptr);
		return {iterator(node_ptr, &tree.root), true};
	}

	void merge(Set& other) {
		auto it = other.begin();
		while (it != other.end()) {
			auto next = std::next(it);
			Node_handle handle = other.extract(it);
			auto [ins_it, inserted] = insert(std::move(handle));
			if (!inserted)
				other.insert(std::move(handle));
			it = next;
		}
	}

	Alloc get_allocator() const noexcept { return Alloc(tree.get_allocator()); }


	bool operator==(const Set& other) const { return tree == other.tree; }

	bool operator!=(const Set& other) const { return !(*this == other); }

	bool operator<(const Set& other) const { return std::lexicographical_compare(begin(), end(), other.begin(), other.end()); }

	bool operator<=(const Set& other) const { return !(other < *this); }

	bool operator>(const Set& other) const { return other < *this; }

	bool operator>=(const Set& other) const { return !(*this < other); }

	Set& operator=(const Set& other) {
		if (this != &other) {
			Set temp(other);
			swap(temp);
		}
		return *this;
	}

	Set& operator=(Set&& other) noexcept {
		if (this != &other) {
			clear();
			tree = std::move(other.tree);
		}
		return *this;
	}

	Set& operator=(std::initializer_list<value_type> ilist) {
		clear();
		for (const auto& item : ilist)
			insert(item);
		return *this;
	}


	constexpr _NODISCARD iterator begin() noexcept { return tree.begin(); }

	constexpr _NODISCARD iterator end() noexcept { return tree.end(); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return tree.begin(); }

	constexpr _NODISCARD const_iterator end() const noexcept { return tree.end(); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return tree.cbegin(); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return tree.cend(); }

	constexpr _NODISCARD reverse_iterator rbegin() noexcept { return tree.rbegin(); }

	constexpr _NODISCARD reverse_iterator rend() noexcept { return tree.rend(); }

	constexpr _NODISCARD const_reverse_iterator rbegin() const noexcept { return tree.rbegin(); }

	constexpr _NODISCARD const_reverse_iterator rend() const noexcept { return tree.rend(); }

	constexpr _NODISCARD const_reverse_iterator crbegin() const noexcept { return tree.crbegin(); }

	constexpr _NODISCARD const_reverse_iterator crend() const noexcept { return tree.crend(); }
};

template <typename Key, typename Compare = std::less<Key>, typename Alloc = std::allocator<Key>>
class Multiset {
public:
	using key_type = Key;
	using value_type = Key;
	using reference = value_type&;
	using const_reference = const value_type&;
	using size_type = size_t;
	using allocator_type = Alloc;

private:
	using Tree_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<value_type>;
	Binary_tree<value_type, Compare, Tree_alloc> tree;

public:
	using iterator = typename decltype(tree)::iterator;
	using const_iterator = typename decltype(tree)::const_iterator;
	using reverse_iterator = typename decltype(tree)::reverse_iterator;
	using const_reverse_iterator = typename decltype(tree)::const_reverse_iterator;
	using key_compare = Compare;
	using value_compare = Compare;


	Multiset() : tree(Compare{}) { }

	explicit Multiset(const Alloc& alloc) : tree(Compare{}, alloc) { }

	Multiset(std::initializer_list<value_type> ilist, const Alloc& alloc = Alloc()) : tree(Compare{}, alloc) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename It>
	Multiset(It first, It last, const Alloc& alloc = Alloc()) : tree(Compare{}, alloc) {
		for (; first != last; ++first)
			insert(*first);
	}

	Multiset(const Multiset& other) : tree(other.tree) { }

	Multiset(const Multiset& other, const Alloc& alloc) : tree(Compare{}, alloc) {
		for (const auto& item : other)
			insert(item);
	}

	Multiset(Multiset&& other) : tree(std::move(other.tree)) { }

	Multiset(Multiset&& other, const Alloc& alloc) : tree(Compare{}, alloc) {
		for (auto& item : other)
			insert(std::move(item));
		other.clear();
	}


	void clear() noexcept { tree.clear(); }

	bool empty() const noexcept { return tree.empty(); }

	size_t size() const noexcept { return tree.size(); }

	size_t max_size() const noexcept { return tree.max_size(); }

	size_t erase(const Key& key) {
		auto range = equal_range(key);
		size_t count = 0;
		for (auto it = range.first; it != range.second;) {
			it = erase(it);
			++count;
		}
		return count;
	}

	iterator erase(iterator pos) { return tree.erase(pos); }

	iterator erase(const_iterator pos) { return tree.erase(pos); }

	iterator erase(const_iterator first, const_iterator last) {
		while (first != last)
			first = erase(first);
		return tree.end();
	}

	iterator find(const Key& key) { return tree.find(key); }

	const_iterator find(const Key& key) const { return tree.find(key); }

	size_t count(const Key& key) const {
		auto range = equal_range(key);
		size_t element_count = 0;
		for (auto it = range.first; it != range.second; ++it)
			++element_count;
		return element_count;
	}

	bool contains(const Key& key) const { return tree.contains(key); }

	auto equal_range(const Key& key) const { return tree.equal_range(key); }

	iterator lower_bound(const Key& key) { return tree.lower_bound(key); }

	const_iterator lower_bound(const Key& key) const { return tree.lower_bound(key); }

	iterator upper_bound(const Key& key) { return tree.upper_bound(key); }

	const_iterator upper_bound(const Key& key) const { return tree.upper_bound(key); }

	void swap(Multiset& other) noexcept { tree.swap(other.tree); }

	iterator insert(const value_type& value) { return tree.insert_multi(value); }

	iterator insert(value_type&& value) { return tree.insert_multi(std::move(value)); }

	iterator insert(const_iterator hint, const value_type& value) { return tree.insert_multi(value); }

	iterator insert(const_iterator hint, value_type&& value) { return tree.insert_multi(std::move(value)); }

	template <typename It>
	void insert(It first, It last) {
		for (; first != last; ++first)
			insert(*first);
	}

	void insert(std::initializer_list<value_type> ilist) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename... Args>
	iterator emplace(Args&&... args) {
		return tree.insert_multi(value_type(std::forward<Args>(args)...));
	}

	template <typename... Args>
	iterator emplace_hint(const_iterator hint, Args&&... args) {
		return tree.insert_multi(value_type(std::forward<Args>(args)...));
	}

	key_compare key_comp() const { return tree.key_comp(); }

	value_compare value_comp() const { return tree.value_comp(); }


	class Node_handle {
	private:
		typename decltype(tree)::Node* ptr = nullptr;
		typename decltype(tree)::Node_alloc alloc;
		friend class Multiset<Key, Compare, Alloc>;


		Node_handle(typename decltype(tree)::Node* raw_node_ptr, typename decltype(tree)::Node_alloc node_allocator) noexcept : ptr(raw_node_ptr), alloc(std::move(node_allocator)) { }

	public:
		Node_handle() = default;

		Node_handle(const Node_handle&) = delete;

		Node_handle(Node_handle&& other) noexcept : ptr(other.ptr), alloc(std::move(other.alloc)) { other.ptr = nullptr; }


		~Node_handle() {
			if (ptr) {
				std::allocator_traits<decltype(alloc)>::destroy(alloc, ptr);
				std::allocator_traits<decltype(alloc)>::deallocate(alloc, ptr, 1);
			}
		}


		value_type& value() const { return ptr->data; }

		const Key& key() const { return ptr->data; }


		Node_handle& operator=(const Node_handle&) = delete;

		Node_handle& operator=(Node_handle&& other) noexcept {
			if (this != &other) {
				if (ptr) {
					std::allocator_traits<decltype(alloc)>::destroy(alloc, ptr);
					std::allocator_traits<decltype(alloc)>::deallocate(alloc, ptr, 1);
				}
				ptr = other.ptr;
				alloc = std::move(other.alloc);
				other.ptr = nullptr;
			}
			return *this;
		}

		explicit operator bool() const { return ptr != nullptr; }
	};


	Node_handle extract(const Key& key) {
		auto it = find(key);
		if (it == end())
			return {};
		auto node = tree.detach_node(it);
		return Node_handle{node, tree.node_alloc_};
	}

	Node_handle extract(const_iterator pos) {
		if (pos == end())
			return {};
		auto node = tree.detach_node(pos);
		return Node_handle{node, tree.node_alloc_};
	}

	iterator insert(Node_handle&& node_handle) {
		if (!node_handle)
			return end();

		auto node_ptr = node_handle.ptr;
		node_handle.ptr = nullptr;

		tree.attach_node(node_ptr);
		return iterator(node_ptr, &tree.root);
	}

	void merge(Multiset& other) {
		auto it = other.begin();
		while (it != other.end()) {
			auto next = std::next(it);
			insert(other.extract(it));
			it = next;
		}
	}

	Alloc get_allocator() const noexcept { return Alloc(tree.get_allocator()); }


	bool operator==(const Multiset& other) const { return tree == other.tree; }

	bool operator!=(const Multiset& other) const { return !(*this == other); }

	bool operator<(const Multiset& other) const { return std::lexicographical_compare(begin(), end(), other.begin(), other.end()); }

	bool operator<=(const Multiset& other) const { return !(other < *this); }

	bool operator>(const Multiset& other) const { return other < *this; }

	bool operator>=(const Multiset& other) const { return !(*this < other); }

	Multiset& operator=(const Multiset& other) {
		if (this != &other) {
			Multiset temp(other);
			swap(temp);
		}
		return *this;
	}

	Multiset& operator=(Multiset&& other) noexcept {
		if (this != &other) {
			clear();
			tree = std::move(other.tree);
		}
		return *this;
	}

	Multiset& operator=(std::initializer_list<value_type> ilist) {
		clear();
		for (const auto& item : ilist)
			insert(item);
		return *this;
	}


	constexpr _NODISCARD iterator begin() noexcept { return tree.begin(); }

	constexpr _NODISCARD iterator end() noexcept { return tree.end(); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return tree.begin(); }

	constexpr _NODISCARD const_iterator end() const noexcept { return tree.end(); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return tree.cbegin(); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return tree.cend(); }

	constexpr _NODISCARD reverse_iterator rbegin() noexcept { return tree.rbegin(); }

	constexpr _NODISCARD reverse_iterator rend() noexcept { return tree.rend(); }

	constexpr _NODISCARD const_reverse_iterator rbegin() const noexcept { return tree.rbegin(); }

	constexpr _NODISCARD const_reverse_iterator rend() const noexcept { return tree.rend(); }

	constexpr _NODISCARD const_reverse_iterator crbegin() const noexcept { return tree.crbegin(); }

	constexpr _NODISCARD const_reverse_iterator crend() const noexcept { return tree.crend(); }
};

template <typename Key, typename Compare, typename Alloc>
void swap(Set<Key, Compare, Alloc>& first, Set<Key, Compare, Alloc>& second) noexcept {
	first.swap(second);
}

template <typename Key, typename Compare, typename Alloc>
void swap(Multiset<Key, Compare, Alloc>& first, Multiset<Key, Compare, Alloc>& second) noexcept {
	first.swap(second);
}


// === Hash table ===

template <typename Value, typename Hash, typename Key_equal, typename Alloc = std::allocator<Value>>
class Hash_table {
private:
	struct Node {
		Value data;
		Node* next_;
		size_t hash_cache;


		template <typename... Args>
		Node(size_t hash, Args&&... args) : data(std::forward<Args>(args)...), next_(nullptr), hash_cache(hash) { }
	};


	using Node_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<Node>;
	using Node_alloc_traits = std::allocator_traits<Node_alloc>;
	using Ptr_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<Node*>;
	using Ptr_alloc_traits = std::allocator_traits<Ptr_alloc>;


	Node_alloc node_alloc_;
	Ptr_alloc ptr_alloc_;

	Node** buckets = nullptr;
	size_t bucket_count_ = 0;
	size_t table_size = 0;
	float max_load_factor_threshold = 1.0f;
	Hash hash_;
	Key_equal equal;
	static constexpr size_t initial_buckets = 8;


	Node** alloc_buckets(size_t initial_bucket_count) {
		Node** ptr = Ptr_alloc_traits::allocate(ptr_alloc_, initial_bucket_count);
		for (size_t i = 0; i < initial_bucket_count; ++i)
			ptr[i] = nullptr;
		return ptr;
	}

	template <typename... Args>
	Node* make_node(size_t hash, Args&&... args) {
		Node* allocated_node_ptr = Node_alloc_traits::allocate(node_alloc_, 1);
		try {
			Node_alloc_traits::construct(node_alloc_, allocated_node_ptr, hash, std::forward<Args>(args)...);
		}
		catch (...) {
			Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
			throw;
		}
		return allocated_node_ptr;
	}

	void free_node(Node* allocated_node_ptr) noexcept {
		Node_alloc_traits::destroy(node_alloc_, allocated_node_ptr);
		Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
	}

	void destroy_chain(Node* node) noexcept {
		while (node) {
			Node* next = node->next_;
			free_node(node);
			node = next;
		}
	}

	void free_buckets() noexcept {
		Ptr_alloc_traits::deallocate(ptr_alloc_, buckets, bucket_count_);
		buckets = nullptr;
	}

	size_t bucket_index(size_t hash) const noexcept { return hash % bucket_count_; }

	size_t first_nonempty(size_t start) const noexcept {
		for (size_t i = start; i < bucket_count_; ++i)
			if (buckets[i])
				return i;
		return bucket_count_;
	}

	void do_rehash(size_t new_bucket_count) {
		Node** new_buckets = alloc_buckets(new_bucket_count);
		for (size_t i = 0; i < bucket_count_; ++i) {
			Node* node = buckets[i];
			while (node) {
				Node* next = node->next_;
				size_t rehash_bucket_index = node->hash_cache % new_bucket_count;
				node->next_ = new_buckets[rehash_bucket_index];
				new_buckets[rehash_bucket_index] = node;
				node = next;
			}
		}
		free_buckets();
		buckets = new_buckets;
		bucket_count_ = new_bucket_count;
	}

	void maybe_rehash() {
		if (load_factor() > max_load_factor_threshold)
			do_rehash(bucket_count_ * 2 + 1);
	}

public:
	template <bool is_const>
	class Base_iterator {
		Node* curr;
		Node** buckets_ptr;
		size_t bucket_count_;
		size_t bucket_index_;
		friend class Hash_table<Value, Hash, Key_equal, Alloc>;

	public:
		using iterator_category = std::forward_iterator_tag;
		using value_type = Value;
		using difference_type = std::ptrdiff_t;
		using pointer = std::conditional_t<is_const, const Value*, Value*>;
		using reference = std::conditional_t<is_const, const Value&, Value&>;


		constexpr Base_iterator(Node* node, Node** bp, size_t bucket_count_arg, size_t bucket_index_arg) noexcept : curr(node), buckets_ptr(bp), bucket_count_(bucket_count_arg), bucket_index_(bucket_index_arg) { }

		template <bool other_const>
		constexpr Base_iterator(const Base_iterator<other_const>& other) noexcept : curr(other.curr), buckets_ptr(other.buckets_ptr), bucket_count_(other.bucket_count_), bucket_index_(other.bucket_index_) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD bool operator==(const Base_iterator& other) const noexcept { return curr == other.curr; }

		constexpr _NODISCARD bool operator!=(const Base_iterator& other) const noexcept { return curr != other.curr; }

		constexpr Base_iterator& operator++() noexcept {
			curr = curr->next_;
			if (!curr) {
				for (++bucket_index_; bucket_index_ < bucket_count_; ++bucket_index_) {
					if (buckets_ptr[bucket_index_]) {
						curr = buckets_ptr[bucket_index_];
						return *this;
					}
				}
			}
			return *this;
		}

		constexpr Base_iterator operator++(int) noexcept {
			Base_iterator tmp = *this;
			++(*this);
			return tmp;
		}

		constexpr _NODISCARD reference operator*() const noexcept { return curr->data; }

		constexpr _NODISCARD pointer operator->() const noexcept { return &curr->data; }
	};

	template <bool is_const>
	class Local_iterator {
		Node* curr;
		friend class Hash_table<Value, Hash, Key_equal, Alloc>;

	public:
		using iterator_category = std::forward_iterator_tag;
		using value_type = Value;
		using difference_type = std::ptrdiff_t;
		using pointer = std::conditional_t<is_const, const Value*, Value*>;
		using reference = std::conditional_t<is_const, const Value&, Value&>;


		constexpr Local_iterator() noexcept : curr(nullptr) { }

		constexpr explicit Local_iterator(Node* node) noexcept : curr(node) { }

		template <bool other_const>
		constexpr Local_iterator(const Local_iterator<other_const>& other) noexcept : curr(other.curr) {
			static_assert(is_const >= other_const, "Error: cannot convert const_iterator to iterator.");
		}


		constexpr _NODISCARD bool operator==(const Local_iterator& other) const noexcept { return curr == other.curr; }

		constexpr _NODISCARD bool operator!=(const Local_iterator& other) const noexcept { return curr != other.curr; }

		constexpr Local_iterator& operator++() noexcept {
			curr = curr->next_;
			return *this;
		}

		constexpr Local_iterator operator++(int) noexcept {
			Local_iterator t = *this;
			++(*this);
			return t;
		}

		constexpr _NODISCARD reference operator*() const noexcept { return curr->data; }

		constexpr _NODISCARD pointer operator->() const noexcept { return &curr->data; }
	};


	using iterator = Base_iterator<false>;
	using const_iterator = Base_iterator<true>;
	using local_iterator = Local_iterator<false>;
	using const_local_iterator = Local_iterator<true>;


	explicit Hash_table(size_t initial_bucket_count = initial_buckets, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}, const Alloc& alloc = Alloc()) : node_alloc_(alloc), ptr_alloc_(alloc), buckets(alloc_buckets(initial_bucket_count)), bucket_count_(initial_bucket_count), table_size(0), max_load_factor_threshold(1.0f), hash_(hash), equal(key_equalizer) { }

	Hash_table(const Hash_table& other) : node_alloc_(Node_alloc_traits::select_on_container_copy_construction(other.node_alloc_)), ptr_alloc_(Ptr_alloc_traits::select_on_container_copy_construction(other.ptr_alloc_)), buckets(alloc_buckets(other.bucket_count_)), bucket_count_(other.bucket_count_), table_size(0), max_load_factor_threshold(other.max_load_factor_threshold), hash_(other.hash_), equal(other.equal) {
		for (size_t i = 0; i < bucket_count_; ++i) {
			Node** tail = &buckets[i];
			for (Node* node = other.buckets[i]; node; node = node->next_) {
				*tail = make_node(node->hash_cache, node->data);
				tail = &(*tail)->next_;
			}
		}
		table_size = other.table_size;
	}

	Hash_table(Hash_table&& other) noexcept : node_alloc_(std::move(other.node_alloc_)), ptr_alloc_(std::move(other.ptr_alloc_)), buckets(other.buckets), bucket_count_(other.bucket_count_), table_size(other.table_size), max_load_factor_threshold(other.max_load_factor_threshold), hash_(std::move(other.hash_)), equal(std::move(other.equal)) {
		other.buckets = alloc_buckets(initial_buckets);
		other.bucket_count_ = initial_buckets;
		other.table_size = 0;
	}


	~Hash_table() {
		clear();
		free_buckets();
	}


	void clear() noexcept {
		for (size_t i = 0; i < bucket_count_; ++i) {
			destroy_chain(buckets[i]);
			buckets[i] = nullptr;
		}
		table_size = 0;
	}

	constexpr _NODISCARD bool empty() const noexcept { return table_size == 0; }

	constexpr _NODISCARD size_t size() const noexcept { return table_size; }

	constexpr _NODISCARD size_t max_size() const noexcept { return std::numeric_limits<size_t>::max() / sizeof(Node); }

	constexpr _NODISCARD size_t bucket_count() const noexcept { return bucket_count_; }

	constexpr _NODISCARD size_t max_bucket_count() const noexcept { return std::numeric_limits<size_t>::max(); }

	constexpr _NODISCARD float load_factor() const noexcept { return bucket_count_ ? float(table_size) / float(bucket_count_) : 0.f; }

	constexpr _NODISCARD float max_load_factor() const noexcept { return max_load_factor_threshold; }

	void max_load_factor(float new_max_load_factor) {
		if (new_max_load_factor <= 0.f)
			throw std::invalid_argument("Hash_table: max_load_factor must be positive");
		max_load_factor_threshold = new_max_load_factor;
	}

	_NODISCARD size_t bucket_size(size_t bucket_idx) const {
		if (bucket_idx >= bucket_count_)
			throw std::out_of_range("Hash_table: bucket index out of range");
		size_t node_count_in_bucket = 0;
		for (Node* node = buckets[bucket_idx]; node; node = node->next_)
			++node_count_in_bucket;
		return node_count_in_bucket;
	}

	_NODISCARD size_t bucket(const Value& value) const { return bucket_index(hash_(value)); }

	void rehash(size_t count) {
		size_t min_bucket_count = size_t(float(table_size) / max_load_factor_threshold) + 1;
		size_t new_bucket_count = count > min_bucket_count ? count : min_bucket_count;
		if (new_bucket_count != bucket_count_)
			do_rehash(new_bucket_count);
	}

	void reserve(size_t count) { rehash(size_t(float(count) / max_load_factor_threshold) + 1); }

	_NODISCARD Hash hash_function() const { return hash_; }

	_NODISCARD Key_equal key_eq() const { return equal; }

	std::pair<iterator, bool> insert_unique(const Value& value) {
		size_t hash = hash_(value);
		size_t target_bucket_index = bucket_index(hash);
		for (Node* node = buckets[target_bucket_index]; node; node = node->next_)
			if (node->hash_cache == hash && equal(node->data, value))
				return {iterator(node, buckets, bucket_count_, target_bucket_index), false};
		Node* new_node = make_node(hash, value);
		new_node->next_ = buckets[target_bucket_index];
		buckets[target_bucket_index] = new_node;
		++table_size;
		maybe_rehash();
		size_t new_bucket_index = bucket_index(hash);
		return {iterator(new_node, buckets, bucket_count_, new_bucket_index), true};
	}

	std::pair<iterator, bool> insert_unique(Value&& value) {
		size_t hash = hash_(value);
		size_t target_bucket_index = bucket_index(hash);
		for (Node* node = buckets[target_bucket_index]; node; node = node->next_)
			if (node->hash_cache == hash && equal(node->data, value))
				return {iterator(node, buckets, bucket_count_, target_bucket_index), false};
		Node* new_node = make_node(hash, std::move(value));
		new_node->next_ = buckets[target_bucket_index];
		buckets[target_bucket_index] = new_node;
		++table_size;
		maybe_rehash();
		size_t new_bucket_index = bucket_index(hash);
		return {iterator(new_node, buckets, bucket_count_, new_bucket_index), true};
	}

	iterator insert_multi(const Value& value) {
		size_t hash = hash_(value);
		Node* new_node = make_node(hash, value);
		size_t target_bucket_index = bucket_index(hash);
		Node** previous_ptr = &buckets[target_bucket_index];
		while (*previous_ptr && !((*previous_ptr)->hash_cache == hash && equal((*previous_ptr)->data, value)))
			previous_ptr = &(*previous_ptr)->next_;
		if (*previous_ptr) {
			Node* equal_node = *previous_ptr;
			while (equal_node->next_ && equal_node->next_->hash_cache == hash && equal(equal_node->next_->data, value))
				equal_node = equal_node->next_;
			new_node->next_ = equal_node->next_;
			equal_node->next_ = new_node;
		}
		else {
			new_node->next_ = buckets[target_bucket_index];
			buckets[target_bucket_index] = new_node;
		}
		++table_size;
		maybe_rehash();
		size_t new_bucket_index = bucket_index(hash);
		return iterator(new_node, buckets, bucket_count_, new_bucket_index);
	}

	iterator insert_multi(Value&& value) {
		size_t hash = hash_(value);
		Node* new_node = make_node(hash, std::move(value));
		size_t target_bucket_index = bucket_index(hash);
		Node** previous_ptr = &buckets[target_bucket_index];
		while (*previous_ptr && !((*previous_ptr)->hash_cache == hash && equal((*previous_ptr)->data, new_node->data)))
			previous_ptr = &(*previous_ptr)->next_;
		if (*previous_ptr) {
			Node* equal_node = *previous_ptr;
			while (equal_node->next_ && equal_node->next_->hash_cache == hash && equal(equal_node->next_->data, new_node->data))
				equal_node = equal_node->next_;
			new_node->next_ = equal_node->next_;
			equal_node->next_ = new_node;
		}
		else {
			new_node->next_ = buckets[target_bucket_index];
			buckets[target_bucket_index] = new_node;
		}
		++table_size;
		maybe_rehash();
		size_t new_bucket_index = bucket_index(hash);
		return iterator(new_node, buckets, bucket_count_, new_bucket_index);
	}

	template <typename... Args>
	std::pair<iterator, bool> emplace_unique(Args&&... args) {
		return insert_unique(Value(std::forward<Args>(args)...));
	}

	template <typename... Args>
	iterator emplace_multi(Args&&... args) {
		return insert_multi(Value(std::forward<Args>(args)...));
	}

	iterator find(const Value& value) {
		size_t hash = hash_(value);
		size_t target_bucket_index = bucket_index(hash);
		for (Node* node = buckets[target_bucket_index]; node; node = node->next_)
			if (node->hash_cache == hash && equal(node->data, value))
				return iterator(node, buckets, bucket_count_, target_bucket_index);
		return end();
	}

	const_iterator find(const Value& value) const {
		size_t hash = hash_(value);
		size_t target_bucket_index = bucket_index(hash);
		for (Node* node = buckets[target_bucket_index]; node; node = node->next_)
			if (node->hash_cache == hash && equal(node->data, value))
				return const_iterator(node, buckets, bucket_count_, target_bucket_index);
		return end();
	}

	bool contains(const Value& value) const { return find(value) != end(); }

	size_t count_unique(const Value& value) const { return find(value) != end() ? 1 : 0; }

	size_t count_multi(const Value& value) const {
		size_t hash = hash_(value);
		size_t target_bucket_index = bucket_index(hash);
		size_t match_count = 0;
		for (Node* node = buckets[target_bucket_index]; node; node = node->next_)
			if (node->hash_cache == hash && equal(node->data, value))
				++match_count;
		return match_count;
	}

	std::pair<iterator, iterator> equal_range(const Value& value) {
		iterator first = find(value);
		if (first == end())
			return {end(), end()};
		iterator last = first;
		++last;
		while (last != end() && equal(*last, value))
			++last;
		return {first, last};
	}

	std::pair<const_iterator, const_iterator> equal_range(const Value& value) const {
		const_iterator first = find(value);
		if (first == end())
			return {end(), end()};
		const_iterator last = first;
		++last;
		while (last != end() && equal(*last, value))
			++last;
		return {first, last};
	}

	iterator erase(const_iterator pos) {
		size_t target_bucket_index = pos.bucket_index_;
		Node* target = pos.curr;
		Node** previous_ptr = &buckets[target_bucket_index];
		while (*previous_ptr && *previous_ptr != target)
			previous_ptr = &(*previous_ptr)->next_;
		if (!*previous_ptr)
			return end();
		iterator next_iterator(target->next_, buckets, bucket_count_, target_bucket_index);
		if (!next_iterator.curr) {
			size_t next_bucket_index = first_nonempty(target_bucket_index + 1);
			next_iterator = iterator(next_bucket_index < bucket_count_ ? buckets[next_bucket_index] : nullptr, buckets, bucket_count_, next_bucket_index);
		}
		*previous_ptr = target->next_;
		free_node(target);
		--table_size;
		return next_iterator;
	}

	iterator erase(const_iterator first, const_iterator last) {
		while (first != last)
			first = erase(first);
		return iterator(last.curr, last.buckets_ptr, last.bucket_count_, last.bucket_index_);
	}

	size_t erase_unique(const Value& value) {
		size_t hash = hash_(value);
		size_t target_bucket_index = bucket_index(hash);
		Node** previous_ptr = &buckets[target_bucket_index];
		while (*previous_ptr) {
			if ((*previous_ptr)->hash_cache == hash && equal((*previous_ptr)->data, value)) {
				Node* node_to_delete = *previous_ptr;
				*previous_ptr = node_to_delete->next_;
				free_node(node_to_delete);
				--table_size;
				return 1;
			}
			previous_ptr = &(*previous_ptr)->next_;
		}
		return 0;
	}

	size_t erase_multi(const Value& value) {
		size_t hash = hash_(value);
		size_t target_bucket_index = bucket_index(hash);
		size_t removed = 0;
		Node** previous_ptr = &buckets[target_bucket_index];
		while (*previous_ptr) {
			if ((*previous_ptr)->hash_cache == hash && equal((*previous_ptr)->data, value)) {
				Node* node_to_delete = *previous_ptr;
				*previous_ptr = node_to_delete->next_;
				free_node(node_to_delete);
				++removed;
				--table_size;
			}
			else {
				previous_ptr = &(*previous_ptr)->next_;
			}
		}
		return removed;
	}

	void swap(Hash_table& other) noexcept {
		std::swap(buckets, other.buckets);
		std::swap(bucket_count_, other.bucket_count_);
		std::swap(table_size, other.table_size);
		std::swap(max_load_factor_threshold, other.max_load_factor_threshold);
		std::swap(hash_, other.hash_);
		std::swap(equal, other.equal);
	}

	Alloc get_allocator() const noexcept { return Alloc(node_alloc_); }


	Hash_table& operator=(const Hash_table& other) {
		if (this != &other) {
			if (Node_alloc_traits::propagate_on_container_copy_assignment::value) {
				node_alloc_ = other.node_alloc_;
				ptr_alloc_ = other.ptr_alloc_;
			}
			Hash_table tmp(other);
			swap(tmp);
		}
		return *this;
	}

	Hash_table& operator=(Hash_table&& other) noexcept {
		if (this != &other) {
			clear();
			free_buckets();
			if (Node_alloc_traits::propagate_on_container_move_assignment::value) {
				node_alloc_ = std::move(other.node_alloc_);
				ptr_alloc_ = std::move(other.ptr_alloc_);
			}
			buckets = other.buckets;
			bucket_count_ = other.bucket_count_;
			table_size = other.table_size;
			max_load_factor_threshold = other.max_load_factor_threshold;
			hash_ = std::move(other.hash_);
			equal = std::move(other.equal);
			other.buckets = alloc_buckets(initial_buckets);
			other.bucket_count_ = initial_buckets;
			other.table_size = 0;
		}
		return *this;
	}

	bool operator==(const Hash_table& other) const {
		if (table_size != other.table_size)
			return false;
		for (const_iterator it = begin(); it != end(); ++it) {
			if (count_multi(*it) != other.count_multi(*it))
				return false;
		}
		return true;
	}

	bool operator!=(const Hash_table& other) const { return !(*this == other); }


	iterator begin() noexcept {
		size_t target_bucket_index = first_nonempty(0);
		return iterator(target_bucket_index < bucket_count_ ? buckets[target_bucket_index] : nullptr, buckets, bucket_count_, target_bucket_index);
	}

	iterator end() noexcept { return iterator(nullptr, buckets, bucket_count_, bucket_count_); }

	const_iterator begin() const noexcept {
		size_t target_bucket_index = first_nonempty(0);
		return const_iterator(target_bucket_index < bucket_count_ ? buckets[target_bucket_index] : nullptr, buckets, bucket_count_, target_bucket_index);
	}

	const_iterator end() const noexcept { return const_iterator(nullptr, buckets, bucket_count_, bucket_count_); }

	const_iterator cbegin() const noexcept { return begin(); }

	const_iterator cend() const noexcept { return end(); }

	local_iterator begin(size_t bucket_idx) {
		if (bucket_idx >= bucket_count_)
			throw std::out_of_range("Hash_table: bucket index out of range");
		return local_iterator(buckets[bucket_idx]);
	}

	local_iterator end(size_t) noexcept { return local_iterator(nullptr); }

	const_local_iterator begin(size_t bucket_idx) const {
		if (bucket_idx >= bucket_count_)
			throw std::out_of_range("Hash_table: bucket index out of range");
		return const_local_iterator(buckets[bucket_idx]);
	}

	const_local_iterator end(size_t) const noexcept { return const_local_iterator(nullptr); }

	const_local_iterator cbegin(size_t bucket_idx) const { return begin(bucket_idx); }

	const_local_iterator cend(size_t bucket_idx) const { return end(bucket_idx); }
};


// === Unordered_map ===

template <typename Key, typename T, typename Hash = std::hash<Key>, typename Key_equal = std::equal_to<Key>>
class Unordered_map {
public:
	using key_type = Key;
	using mapped_type = T;
	using value_type = std::pair<const Key, T>;
	using reference = value_type&;
	using const_reference = const value_type&;
	using size_type = size_t;

private:
	struct Hash_by_key {
		Hash hash_by_key_;


		size_t operator()(const value_type& value) const { return hash_by_key_(value.first); }
	};

	struct Key_equal_by_key {
		Key_equal key_equal_;


		bool operator()(const value_type& left_pair, const value_type& right_pair) const { return key_equal_(left_pair.first, right_pair.first); }
	};


	Hash_table<value_type, Hash_by_key, Key_equal_by_key> table;

public:
	using iterator = typename decltype(table)::iterator;
	using const_iterator = typename decltype(table)::const_iterator;
	using local_iterator = typename decltype(table)::local_iterator;
	using const_local_iterator = typename decltype(table)::const_local_iterator;
	using hasher = Hash;
	using key_equal = Key_equal;


	Unordered_map() : table(8, Hash_by_key{Hash{}}, Key_equal_by_key{Key_equal{}}) { }

	explicit Unordered_map(size_t bucket_count_, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, Hash_by_key{hash}, Key_equal_by_key{key_equalizer}) { }

	Unordered_map(std::initializer_list<value_type> ilist, size_t bucket_count_ = 8, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, Hash_by_key{hash}, Key_equal_by_key{key_equalizer}) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename It>
	Unordered_map(It first, It last, size_t bucket_count_ = 8, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, Hash_by_key{hash}, Key_equal_by_key{key_equalizer}) {
		for (; first != last; ++first)
			insert(*first);
	}

	Unordered_map(const Unordered_map& other) : table(other.table) { }

	Unordered_map(Unordered_map&& other) noexcept : table(std::move(other.table)) { }


	void clear() noexcept { table.clear(); }

	bool empty() const noexcept { return table.empty(); }

	size_t size() const noexcept { return table.size(); }

	size_t max_size() const noexcept { return table.max_size(); }

	size_t erase(const Key& key) { return table.erase_unique(value_type(key, T{})); }

	iterator erase(iterator pos) { return table.erase(pos); }

	iterator erase(const_iterator pos) { return table.erase(pos); }

	iterator erase(const_iterator first, const_iterator last) { return table.erase(first, last); }

	iterator find(const Key& key) { return table.find(value_type(key, T{})); }

	const_iterator find(const Key& key) const { return table.find(value_type(key, T{})); }

	size_t count(const Key& key) const { return table.count_unique(value_type(key, T{})); }

	bool contains(const Key& key) const { return find(key) != end(); }

	std::pair<iterator, iterator> equal_range(const Key& key) { return table.equal_range(value_type(key, T{})); }

	std::pair<const_iterator, const_iterator> equal_range(const Key& key) const { return table.equal_range(value_type(key, T{})); }

	T& at(const Key& key) {
		auto it = find(key);
		if (it == end())
			throw std::out_of_range("Unordered_map: key not found");
		return it->second;
	}

	const T& at(const Key& key) const {
		auto it = find(key);
		if (it == end())
			throw std::out_of_range("Unordered_map: key not found");
		return it->second;
	}

	void swap(Unordered_map& other) noexcept { table.swap(other.table); }

	std::pair<iterator, bool> insert(const value_type& value) { return table.insert_unique(value); }

	std::pair<iterator, bool> insert(value_type&& value) { return table.insert_unique(std::move(value)); }

	iterator insert(const_iterator, const value_type& value) { return table.insert_unique(value).first; }

	iterator insert(const_iterator, value_type&& value) { return table.insert_unique(std::move(value)).first; }

	template <typename It>
	void insert(It first, It last) {
		for (; first != last; ++first)
			insert(*first);
	}

	void insert(std::initializer_list<value_type> ilist) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename... Args>
	std::pair<iterator, bool> emplace(Args&&... args) {
		return table.emplace_unique(std::forward<Args>(args)...);
	}

	template <typename... Args>
	iterator emplace_hint(const_iterator, Args&&... args) {
		return table.emplace_unique(std::forward<Args>(args)...).first;
	}

	template <typename M>
	std::pair<iterator, bool> insert_or_assign(const Key& key, M&& obj) {
		auto it = find(key);
		if (it != end()) {
			it->second = std::forward<M>(obj);
			return {it, false};
		}
		return table.insert_unique(value_type(key, std::forward<M>(obj)));
	}

	template <typename M>
	std::pair<iterator, bool> insert_or_assign(Key&& key, M&& obj) {
		auto it = find(key);
		if (it != end()) {
			it->second = std::forward<M>(obj);
			return {it, false};
		}
		return table.insert_unique(value_type(std::move(key), std::forward<M>(obj)));
	}

	template <typename... Args>
	std::pair<iterator, bool> try_emplace(const Key& key, Args&&... args) {
		auto it = find(key);
		if (it != end())
			return {it, false};
		return table.insert_unique(value_type(std::piecewise_construct, std::forward_as_tuple(key), std::forward_as_tuple(std::forward<Args>(args)...)));
	}

	template <typename... Args>
	std::pair<iterator, bool> try_emplace(Key&& key, Args&&... args) {
		auto it = find(key);
		if (it != end())
			return {it, false};
		return table.insert_unique(value_type(std::piecewise_construct, std::forward_as_tuple(std::move(key)), std::forward_as_tuple(std::forward<Args>(args)...)));
	}

	size_t bucket_count() const noexcept { return table.bucket_count(); }

	size_t max_bucket_count() const noexcept { return table.max_bucket_count(); }

	size_t bucket_size(size_t element_count) const { return table.bucket_size(element_count); }

	size_t bucket(const Key& key) const { return table.bucket(value_type(key, T{})); }

	float load_factor() const noexcept { return table.load_factor(); }

	float max_load_factor() const noexcept { return table.max_load_factor(); }

	void max_load_factor(float new_max_load_factor) { table.max_load_factor(new_max_load_factor); }

	void rehash(size_t count) { table.rehash(count); }

	void reserve(size_t count) { table.reserve(count); }

	hasher hash_function() const { return table.hash_function().hash_by_key_; }

	key_equal key_eq() const { return table.key_eq().key_equal_; }

	auto get_allocator() const noexcept { return table.get_allocator(); }


	T& operator[](const Key& key) {
		auto result = table.insert_unique(value_type(key, T{}));
		return result.first->second;
	}

	T& operator[](Key&& key) {
		auto result = table.insert_unique(value_type(std::move(key), T{}));
		return result.first->second;
	}

	bool operator==(const Unordered_map& other) const { return table == other.table; }

	bool operator!=(const Unordered_map& other) const { return !(*this == other); }

	Unordered_map& operator=(const Unordered_map& other) {
		if (this != &other) {
			Unordered_map tmp(other);
			swap(tmp);
		}
		return *this;
	}

	Unordered_map& operator=(Unordered_map&& other) noexcept {
		if (this != &other) {
			clear();
			table = std::move(other.table);
		}
		return *this;
	}

	Unordered_map& operator=(std::initializer_list<value_type> ilist) {
		clear();
		for (const auto& item : ilist)
			insert(item);
		return *this;
	}


	constexpr _NODISCARD iterator begin() noexcept { return table.begin(); }

	constexpr _NODISCARD iterator end() noexcept { return table.end(); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return table.begin(); }

	constexpr _NODISCARD const_iterator end() const noexcept { return table.end(); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return table.cbegin(); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return table.cend(); }

	local_iterator begin(size_t element_count) { return table.begin(element_count); }

	local_iterator end(size_t element_count) { return table.end(element_count); }

	const_local_iterator begin(size_t element_count) const { return table.begin(element_count); }

	const_local_iterator end(size_t element_count) const { return table.end(element_count); }

	const_local_iterator cbegin(size_t element_count) const { return table.cbegin(element_count); }

	const_local_iterator cend(size_t element_count) const { return table.cend(element_count); }
};

template <typename Key, typename T, typename Hash = std::hash<Key>, typename Key_equal = std::equal_to<Key>>
class Unordered_multimap {
public:
	using key_type = Key;
	using mapped_type = T;
	using value_type = std::pair<const Key, T>;
	using reference = value_type&;
	using const_reference = const value_type&;
	using size_type = size_t;

private:
	struct Hash_by_key {
		Hash hash_by_key_;


		size_t operator()(const value_type& value) const { return hash_by_key_(value.first); }
	};

	struct Key_equal_by_key {
		Key_equal key_equal_;


		bool operator()(const value_type& left_pair, const value_type& right_pair) const { return key_equal_(left_pair.first, right_pair.first); }
	};


	Hash_table<value_type, Hash_by_key, Key_equal_by_key> table;

public:
	using iterator = typename decltype(table)::iterator;
	using const_iterator = typename decltype(table)::const_iterator;
	using local_iterator = typename decltype(table)::local_iterator;
	using const_local_iterator = typename decltype(table)::const_local_iterator;
	using hasher = Hash;
	using key_equal = Key_equal;


	Unordered_multimap() : table(8, Hash_by_key{Hash{}}, Key_equal_by_key{Key_equal{}}) { }

	explicit Unordered_multimap(size_t bucket_count_, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, Hash_by_key{hash}, Key_equal_by_key{key_equalizer}) { }

	Unordered_multimap(std::initializer_list<value_type> ilist, size_t bucket_count_ = 8, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, Hash_by_key{hash}, Key_equal_by_key{key_equalizer}) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename It>
	Unordered_multimap(It first, It last, size_t bucket_count_ = 8, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, Hash_by_key{hash}, Key_equal_by_key{key_equalizer}) {
		for (; first != last; ++first)
			insert(*first);
	}

	Unordered_multimap(const Unordered_multimap& other) : table(other.table) { }

	Unordered_multimap(Unordered_multimap&& other) noexcept : table(std::move(other.table)) { }


	void clear() noexcept { table.clear(); }

	bool empty() const noexcept { return table.empty(); }

	size_t size() const noexcept { return table.size(); }

	size_t max_size() const noexcept { return table.max_size(); }

	size_t erase(const Key& key) { return table.erase_multi(value_type(key, T{})); }

	iterator erase(iterator pos) { return table.erase(pos); }

	iterator erase(const_iterator pos) { return table.erase(pos); }

	iterator erase(const_iterator first, const_iterator last) { return table.erase(first, last); }

	iterator find(const Key& key) { return table.find(value_type(key, T{})); }

	const_iterator find(const Key& key) const { return table.find(value_type(key, T{})); }

	size_t count(const Key& key) const { return table.count_multi(value_type(key, T{})); }

	bool contains(const Key& key) const { return find(key) != end(); }

	std::pair<iterator, iterator> equal_range(const Key& key) { return table.equal_range(value_type(key, T{})); }

	std::pair<const_iterator, const_iterator> equal_range(const Key& key) const { return table.equal_range(value_type(key, T{})); }

	void swap(Unordered_multimap& other) noexcept { table.swap(other.table); }

	iterator insert(const value_type& value) { return table.insert_multi(value); }

	iterator insert(value_type&& value) { return table.insert_multi(std::move(value)); }

	iterator insert(const_iterator, const value_type& value) { return table.insert_multi(value); }

	iterator insert(const_iterator, value_type&& value) { return table.insert_multi(std::move(value)); }

	template <typename It>
	void insert(It first, It last) {
		for (; first != last; ++first)
			insert(*first);
	}

	void insert(std::initializer_list<value_type> ilist) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename... Args>
	iterator emplace(Args&&... args) {
		return table.emplace_multi(std::forward<Args>(args)...);
	}

	template <typename... Args>
	iterator emplace_hint(const_iterator, Args&&... args) {
		return table.emplace_multi(std::forward<Args>(args)...);
	}

	size_t bucket_count() const noexcept { return table.bucket_count(); }

	size_t max_bucket_count() const noexcept { return table.max_bucket_count(); }

	size_t bucket_size(size_t element_count) const { return table.bucket_size(element_count); }

	size_t bucket(const Key& key) const { return table.bucket(value_type(key, T{})); }

	float load_factor() const noexcept { return table.load_factor(); }

	float max_load_factor() const noexcept { return table.max_load_factor(); }

	void max_load_factor(float new_max_load_factor) { table.max_load_factor(new_max_load_factor); }

	void rehash(size_t count) { table.rehash(count); }

	void reserve(size_t count) { table.reserve(count); }

	hasher hash_function() const { return table.hash_function().hash_by_key_; }

	key_equal key_eq() const { return table.key_eq().key_equal_; }

	auto get_allocator() const noexcept { return table.get_allocator(); }


	bool operator==(const Unordered_multimap& other) const { return table == other.table; }

	bool operator!=(const Unordered_multimap& other) const { return !(*this == other); }

	Unordered_multimap& operator=(const Unordered_multimap& other) {
		if (this != &other) {
			Unordered_multimap tmp(other);
			swap(tmp);
		}
		return *this;
	}

	Unordered_multimap& operator=(Unordered_multimap&& other) noexcept {
		if (this != &other) {
			clear();
			table = std::move(other.table);
		}
		return *this;
	}

	Unordered_multimap& operator=(std::initializer_list<value_type> ilist) {
		clear();
		for (const auto& item : ilist)
			insert(item);
		return *this;
	}


	constexpr _NODISCARD iterator begin() noexcept { return table.begin(); }

	constexpr _NODISCARD iterator end() noexcept { return table.end(); }

	constexpr _NODISCARD const_iterator begin() const noexcept { return table.begin(); }

	constexpr _NODISCARD const_iterator end() const noexcept { return table.end(); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return table.cbegin(); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return table.cend(); }

	local_iterator begin(size_t element_count) { return table.begin(element_count); }

	local_iterator end(size_t element_count) { return table.end(element_count); }

	const_local_iterator begin(size_t element_count) const { return table.begin(element_count); }

	const_local_iterator end(size_t element_count) const { return table.end(element_count); }

	const_local_iterator cbegin(size_t element_count) const { return table.cbegin(element_count); }

	const_local_iterator cend(size_t element_count) const { return table.cend(element_count); }
};

template <typename Key, typename T, typename Hash, typename Key_equal>
void swap(Unordered_map<Key, T, Hash, Key_equal>& first, Unordered_map<Key, T, Hash, Key_equal>& second) noexcept {
	first.swap(second);
}

template <typename Key, typename T, typename Hash, typename Key_equal>
void swap(Unordered_multimap<Key, T, Hash, Key_equal>& first, Unordered_multimap<Key, T, Hash, Key_equal>& second) noexcept {
	first.swap(second);
}


// === Unordered_set ===

template <typename Key, typename Hash = std::hash<Key>, typename Key_equal = std::equal_to<Key>>
class Unordered_set {
public:
	using key_type = Key;
	using value_type = Key;
	using reference = const value_type&;
	using const_reference = const value_type&;
	using size_type = size_t;

private:
	Hash_table<Key, Hash, Key_equal> table;

public:
	using iterator = typename decltype(table)::const_iterator;
	using const_iterator = typename decltype(table)::const_iterator;
	using local_iterator = typename decltype(table)::const_local_iterator;
	using const_local_iterator = typename decltype(table)::const_local_iterator;
	using hasher = Hash;
	using key_equal = Key_equal;


	Unordered_set() : table(8, Hash{}, Key_equal{}) { }

	explicit Unordered_set(size_t bucket_count_, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, hash, key_equalizer) { }

	Unordered_set(std::initializer_list<value_type> ilist, size_t bucket_count_ = 8, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, hash, key_equalizer) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename It>
	Unordered_set(It first, It last, size_t bucket_count_ = 8, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, hash, key_equalizer) {
		for (; first != last; ++first)
			insert(*first);
	}

	Unordered_set(const Unordered_set& other) : table(other.table) { }

	Unordered_set(Unordered_set&& other) noexcept : table(std::move(other.table)) { }


	void clear() noexcept { table.clear(); }

	bool empty() const noexcept { return table.empty(); }

	size_t size() const noexcept { return table.size(); }

	size_t max_size() const noexcept { return table.max_size(); }

	size_t erase(const Key& key) { return table.erase_unique(key); }

	iterator erase(const_iterator pos) { return table.erase(pos); }

	iterator erase(const_iterator first, const_iterator last) { return table.erase(first, last); }

	const_iterator find(const Key& key) const { return table.find(key); }

	size_t count(const Key& key) const { return table.count_unique(key); }

	bool contains(const Key& key) const { return table.contains(key); }

	std::pair<const_iterator, const_iterator> equal_range(const Key& key) const { return table.equal_range(key); }

	void swap(Unordered_set& other) noexcept { table.swap(other.table); }

	std::pair<iterator, bool> insert(const value_type& value) { return table.insert_unique(value); }

	std::pair<iterator, bool> insert(value_type&& value) { return table.insert_unique(std::move(value)); }

	iterator insert(const_iterator, const value_type& value) { return table.insert_unique(value).first; }

	iterator insert(const_iterator, value_type&& value) { return table.insert_unique(std::move(value)).first; }

	template <typename It>
	void insert(It first, It last) {
		for (; first != last; ++first)
			insert(*first);
	}

	void insert(std::initializer_list<value_type> ilist) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename... Args>
	std::pair<iterator, bool> emplace(Args&&... args) {
		return table.emplace_unique(std::forward<Args>(args)...);
	}

	template <typename... Args>
	iterator emplace_hint(const_iterator, Args&&... args) {
		return table.emplace_unique(std::forward<Args>(args)...).first;
	}

	size_t bucket_count() const noexcept { return table.bucket_count(); }

	size_t max_bucket_count() const noexcept { return table.max_bucket_count(); }

	size_t bucket_size(size_t element_count) const { return table.bucket_size(element_count); }

	size_t bucket(const Key& key) const { return table.bucket(key); }

	float load_factor() const noexcept { return table.load_factor(); }

	float max_load_factor() const noexcept { return table.max_load_factor(); }

	void max_load_factor(float new_max_load_factor) { table.max_load_factor(new_max_load_factor); }

	void rehash(size_t count) { table.rehash(count); }

	void reserve(size_t count) { table.reserve(count); }

	hasher hash_function() const { return table.hash_function(); }

	key_equal key_eq() const { return table.key_eq(); }

	auto get_allocator() const noexcept { return table.get_allocator(); }


	bool operator==(const Unordered_set& other) const { return table == other.table; }

	bool operator!=(const Unordered_set& other) const { return !(*this == other); }

	Unordered_set& operator=(const Unordered_set& other) {
		if (this != &other) {
			Unordered_set tmp(other);
			swap(tmp);
		}
		return *this;
	}

	Unordered_set& operator=(Unordered_set&& other) noexcept {
		if (this != &other) {
			clear();
			table = std::move(other.table);
		}
		return *this;
	}

	Unordered_set& operator=(std::initializer_list<value_type> ilist) {
		clear();
		for (const auto& item : ilist)
			insert(item);
		return *this;
	}


	constexpr _NODISCARD const_iterator begin() const noexcept { return table.cbegin(); }

	constexpr _NODISCARD const_iterator end() const noexcept { return table.cend(); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return table.cbegin(); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return table.cend(); }

	const_local_iterator begin(size_t element_count) const { return table.cbegin(element_count); }

	const_local_iterator end(size_t element_count) const { return table.cend(element_count); }

	const_local_iterator cbegin(size_t element_count) const { return table.cbegin(element_count); }

	const_local_iterator cend(size_t element_count) const { return table.cend(element_count); }
};

template <typename Key, typename Hash = std::hash<Key>, typename Key_equal = std::equal_to<Key>>
class Unordered_multiset {
public:
	using key_type = Key;
	using value_type = Key;
	using reference = const value_type&;
	using const_reference = const value_type&;
	using size_type = size_t;

private:
	Hash_table<Key, Hash, Key_equal> table;

public:
	using iterator = typename decltype(table)::const_iterator;
	using const_iterator = typename decltype(table)::const_iterator;
	using local_iterator = typename decltype(table)::const_local_iterator;
	using const_local_iterator = typename decltype(table)::const_local_iterator;
	using hasher = Hash;
	using key_equal = Key_equal;


	Unordered_multiset() : table(8, Hash{}, Key_equal{}) { }

	explicit Unordered_multiset(size_t bucket_count_, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, hash, key_equalizer) { }

	Unordered_multiset(std::initializer_list<value_type> ilist, size_t bucket_count_ = 8, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, hash, key_equalizer) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename It>
	Unordered_multiset(It first, It last, size_t bucket_count_ = 8, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}) : table(bucket_count_, hash, key_equalizer) {
		for (; first != last; ++first)
			insert(*first);
	}

	Unordered_multiset(const Unordered_multiset& other) : table(other.table) { }

	Unordered_multiset(Unordered_multiset&& other) noexcept : table(std::move(other.table)) { }


	void clear() noexcept { table.clear(); }

	bool empty() const noexcept { return table.empty(); }

	size_t size() const noexcept { return table.size(); }

	size_t max_size() const noexcept { return table.max_size(); }

	size_t erase(const Key& key) { return table.erase_multi(key); }

	iterator erase(const_iterator pos) { return table.erase(pos); }

	iterator erase(const_iterator first, const_iterator last) { return table.erase(first, last); }

	const_iterator find(const Key& key) const { return table.find(key); }

	size_t count(const Key& key) const { return table.count_multi(key); }

	bool contains(const Key& key) const { return table.contains(key); }

	std::pair<const_iterator, const_iterator> equal_range(const Key& key) const { return table.equal_range(key); }

	void swap(Unordered_multiset& other) noexcept { table.swap(other.table); }

	iterator insert(const value_type& value) { return table.insert_multi(value); }

	iterator insert(value_type&& value) { return table.insert_multi(std::move(value)); }

	iterator insert(const_iterator, const value_type& value) { return table.insert_multi(value); }

	iterator insert(const_iterator, value_type&& value) { return table.insert_multi(std::move(value)); }

	template <typename It>
	void insert(It first, It last) {
		for (; first != last; ++first)
			insert(*first);
	}

	void insert(std::initializer_list<value_type> ilist) {
		for (const auto& item : ilist)
			insert(item);
	}

	template <typename... Args>
	iterator emplace(Args&&... args) {
		return table.emplace_multi(std::forward<Args>(args)...);
	}

	template <typename... Args>
	iterator emplace_hint(const_iterator, Args&&... args) {
		return table.emplace_multi(std::forward<Args>(args)...);
	}

	size_t bucket_count() const noexcept { return table.bucket_count(); }

	size_t max_bucket_count() const noexcept { return table.max_bucket_count(); }

	size_t bucket_size(size_t element_count) const { return table.bucket_size(element_count); }

	size_t bucket(const Key& key) const { return table.bucket(key); }

	float load_factor() const noexcept { return table.load_factor(); }

	float max_load_factor() const noexcept { return table.max_load_factor(); }

	void max_load_factor(float new_max_load_factor) { table.max_load_factor(new_max_load_factor); }

	void rehash(size_t count) { table.rehash(count); }

	void reserve(size_t count) { table.reserve(count); }

	hasher hash_function() const { return table.hash_function(); }

	key_equal key_eq() const { return table.key_eq(); }

	auto get_allocator() const noexcept { return table.get_allocator(); }


	bool operator==(const Unordered_multiset& other) const { return table == other.table; }

	bool operator!=(const Unordered_multiset& other) const { return !(*this == other); }

	Unordered_multiset& operator=(const Unordered_multiset& other) {
		if (this != &other) {
			Unordered_multiset tmp(other);
			swap(tmp);
		}
		return *this;
	}

	Unordered_multiset& operator=(Unordered_multiset&& other) noexcept {
		if (this != &other) {
			clear();
			table = std::move(other.table);
		}
		return *this;
	}

	Unordered_multiset& operator=(std::initializer_list<value_type> ilist) {
		clear();
		for (const auto& item : ilist)
			insert(item);
		return *this;
	}


	constexpr _NODISCARD const_iterator begin() const noexcept { return table.cbegin(); }

	constexpr _NODISCARD const_iterator end() const noexcept { return table.cend(); }

	constexpr _NODISCARD const_iterator cbegin() const noexcept { return table.cbegin(); }

	constexpr _NODISCARD const_iterator cend() const noexcept { return table.cend(); }

	const_local_iterator begin(size_t element_count) const { return table.cbegin(element_count); }

	const_local_iterator end(size_t element_count) const { return table.cend(element_count); }

	const_local_iterator cbegin(size_t element_count) const { return table.cbegin(element_count); }

	const_local_iterator cend(size_t element_count) const { return table.cend(element_count); }
};

template <typename Key, typename Hash, typename Key_equal>
void swap(Unordered_set<Key, Hash, Key_equal>& first, Unordered_set<Key, Hash, Key_equal>& second) noexcept {
	first.swap(second);
}

template <typename Key, typename Hash, typename Key_equal>
void swap(Unordered_multiset<Key, Hash, Key_equal>& first, Unordered_multiset<Key, Hash, Key_equal>& second) noexcept {
	first.swap(second);
}


// === Thread_safe<Container> ===

template <typename Container>
class Thread_safe {
private:
	Container container;
	mutable std::shared_mutex access_mutex;

public:
	using container_type = Container;
	using value_type = typename Container::value_type;
	using size_type = size_t;


	Thread_safe() = default;

	explicit Thread_safe(const Container& src) : container(src) { }

	explicit Thread_safe(Container&& src) : container(std::move(src)) { }


	size_t size() const {
		std::shared_lock bucket_lock(access_mutex);
		return container.size();
	}

	bool empty() const {
		std::shared_lock bucket_lock(access_mutex);
		return container.empty();
	}

	void clear() {
		std::unique_lock lock(access_mutex);
		container.clear();
	}

	template <typename Fn>
	auto read(Fn&& visitor_fn) const -> decltype(visitor_fn(container)) {
		std::shared_lock bucket_lock(access_mutex);
		return visitor_fn(container);
	}

	template <typename Fn>
	auto write(Fn&& visitor_fn) -> decltype(visitor_fn(container)) {
		std::unique_lock bucket_lock(access_mutex);
		return visitor_fn(container);
	}

	Container snapshot() const {
		std::shared_lock bucket_lock(access_mutex);
		return container;
	}

	void swap(Thread_safe& other) noexcept {
		if (this == &other)
			return;
		std::scoped_lock bucket_lock(access_mutex, other.access_mutex);
		std::swap(container, other.container);
	}

	auto get_allocator() const noexcept { return container.get_allocator(); }


	Thread_safe& operator=(const Thread_safe& other) {
		if (this != &other) {
			std::unique_lock lock_write(access_mutex, std::defer_lock);
			std::shared_lock lock_read(other.access_mutex, std::defer_lock);
			std::lock(lock_write, lock_read);
			container = other.container;
		}
		return *this;
	}

	Thread_safe& operator=(Thread_safe&& other) noexcept {
		if (this != &other) {
			std::scoped_lock bucket_lock(access_mutex, other.access_mutex);
			container = std::move(other.container);
		}
		return *this;
	}
};

template <typename C>
void swap(Thread_safe<C>& first, Thread_safe<C>& second) noexcept {
	first.swap(second);
}


// === Concurrent_hash_table ===

template <typename Value, typename Hash, typename Key_equal, typename Alloc = std::allocator<Value>>
class Concurrent_hash_table {
private:
	struct Node {
		Value data;
		Node* next_;
		size_t hash_cache;


		template <typename... Args>
		explicit Node(size_t hash, Args&&... args) : data(std::forward<Args>(args)...), next_(nullptr), hash_cache(hash) { }
	};


	using Node_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<Node>;
	using Node_alloc_traits = std::allocator_traits<Node_alloc>;


	Node_alloc node_alloc_;


	template <typename... Args>
	Node* make_node(size_t hash, Args&&... args) {
		Node* allocated_node_ptr = Node_alloc_traits::allocate(node_alloc_, 1);
		try {
			Node_alloc_traits::construct(node_alloc_, allocated_node_ptr, hash, std::forward<Args>(args)...);
		}
		catch (...) {
			Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
			throw;
		}
		return allocated_node_ptr;
	}

	void free_node(Node* allocated_node_ptr) noexcept {
		Node_alloc_traits::destroy(node_alloc_, allocated_node_ptr);
		Node_alloc_traits::deallocate(node_alloc_, allocated_node_ptr, 1);
	}


	struct Bucket {
		Node* head = nullptr;
		std::mutex access_mutex;


		Bucket() = default;

		Bucket(const Bucket&) = delete;


		~Bucket() = default;


		Bucket& operator=(const Bucket&) = delete;
	};


	Bucket* buckets = nullptr;
	size_t bucket_count_ = 0;
	std::atomic<size_t> hash_table_size{0};
	float max_load_factor_threshold = 1.0f;
	mutable std::shared_mutex rehash_mtx;
	Hash hash_;
	Key_equal equal;
	static constexpr size_t initial_buckets = 16;


	size_t compute_bucket_index(size_t hash) const noexcept { return hash % bucket_count_; }

	void init_buckets(size_t initial_bucket_count) {
		buckets = new Bucket[initial_bucket_count];
		bucket_count_ = initial_bucket_count;
	}

	void free_all_nodes() noexcept {
		for (size_t i = 0; i < bucket_count_; ++i) {
			Node* node = buckets[i].head;
			buckets[i].head = nullptr;
			while (node) {
				Node* next = node->next_;
				free_node(node);
				node = next;
			}
		}
	}

	void maybe_rehash() {
		float current_load_factor = float(hash_table_size.load(std::memory_order_relaxed)) / float(bucket_count_);
		if (current_load_factor <= max_load_factor_threshold)
			return;

		std::unique_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		current_load_factor = float(hash_table_size.load(std::memory_order_relaxed)) / float(bucket_count_);

		if (current_load_factor <= max_load_factor_threshold)
			return;

		size_t new_bucket_count = bucket_count_ * 2 + 1;
		Bucket* new_buckets = new Bucket[new_bucket_count];

		for (size_t i = 0; i < bucket_count_; ++i)
			buckets[i].access_mutex.lock();
		for (size_t i = 0; i < bucket_count_; ++i) {
			Node* node = buckets[i].head;
			buckets[i].head = nullptr;
			while (node) {
				Node* next = node->next_;
				size_t rehash_bucket_index = node->hash_cache % new_bucket_count;
				node->next_ = new_buckets[rehash_bucket_index].head;
				new_buckets[rehash_bucket_index].head = node;
				node = next;
			}
		}
		for (size_t i = 0; i < bucket_count_; ++i)
			buckets[i].access_mutex.unlock();

		delete[] buckets;
		buckets = new_buckets;
		bucket_count_ = new_bucket_count;
	}

public:
	explicit Concurrent_hash_table(size_t initial_bucket_count = initial_buckets, const Hash& hash = Hash{}, const Key_equal& key_equalizer = Key_equal{}, const Alloc& alloc = Alloc()) : node_alloc_(alloc), hash_(hash), equal(key_equalizer) { init_buckets(initial_bucket_count); }

	Concurrent_hash_table(const Concurrent_hash_table& other) : node_alloc_(Node_alloc_traits::select_on_container_copy_construction(other.node_alloc_)), hash_(other.hash_), equal(other.equal) {
		init_buckets(other.bucket_count_);
		for (size_t i = 0; i < other.bucket_count_; ++i) {
			std::unique_lock<std::mutex> bucket_lock(other.buckets[i].access_mutex);
			Node** tail = &buckets[i].head;

			for (Node* node = other.buckets[i].head; node; node = node->next_) {
				*tail = make_node(node->hash_cache, node->data);
				tail = &(*tail)->next_;
			}
		}
		hash_table_size.store(other.hash_table_size.load());
	}

	Concurrent_hash_table(Concurrent_hash_table&&) = delete;


	~Concurrent_hash_table() {
		free_all_nodes();
		delete[] buckets;
	}


	size_t size() const noexcept { return hash_table_size.load(std::memory_order_relaxed); }

	bool empty() const noexcept { return size() == 0; }

	size_t bucket_count() const noexcept { return bucket_count_; }

	float load_factor() const noexcept { return bucket_count_ ? float(hash_table_size.load()) / float(bucket_count_) : 0.f; }

	float max_load_factor() const noexcept { return max_load_factor_threshold; }

	void max_load_factor(float value) {
		if (value <= 0.f)
			throw std::invalid_argument("max_load_factor must be > 0");
		max_load_factor_threshold = value;
	}

	Hash hash_function() const { return hash_; }

	Key_equal key_eq() const { return equal; }

	bool contains(const Value& value) const {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		size_t hash = hash_(value), target_bucket_index = compute_bucket_index(hash);
		std::unique_lock<std::mutex> bucket_lock(buckets[target_bucket_index].access_mutex);
		for (Node* node = buckets[target_bucket_index].head; node; node = node->next_)
			if (node->hash_cache == hash && equal(node->data, value))
				return true;
		return false;
	}

	std::pair<bool, Value> find(const Value& value) const {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		size_t hash = hash_(value), target_bucket_index = compute_bucket_index(hash);
		std::unique_lock<std::mutex> bucket_lock(buckets[target_bucket_index].access_mutex);
		for (Node* node = buckets[target_bucket_index].head; node; node = node->next_)
			if (node->hash_cache == hash && equal(node->data, value))
				return {true, node->data};
		return {false, Value{}};
	}

	size_t count(const Value& value) const {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		size_t hash = hash_(value), target_bucket_index = compute_bucket_index(hash);
		std::unique_lock<std::mutex> bucket_lock(buckets[target_bucket_index].access_mutex);
		size_t match_count = 0;
		for (Node* node = buckets[target_bucket_index].head; node; node = node->next_)
			if (node->hash_cache == hash && equal(node->data, value))
				++match_count;
		return match_count;
	}

	bool insert_unique(const Value& value) {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		size_t hash = hash_(value), target_bucket_index = compute_bucket_index(hash);
		{
			std::unique_lock<std::mutex> bucket_lock(buckets[target_bucket_index].access_mutex);
			for (Node* node = buckets[target_bucket_index].head; node; node = node->next_)
				if (node->hash_cache == hash && equal(node->data, value))
					return false;
			Node* new_node = make_node(hash, value);
			new_node->next_ = buckets[target_bucket_index].head;
			buckets[target_bucket_index].head = new_node;
		}
		rehash_lock.unlock();
		hash_table_size.fetch_add(1, std::memory_order_relaxed);
		maybe_rehash();
		return true;
	}

	bool insert_unique(Value&& value) {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		size_t hash = hash_(value), target_bucket_index = compute_bucket_index(hash);
		{
			std::unique_lock<std::mutex> bucket_lock(buckets[target_bucket_index].access_mutex);
			for (Node* node = buckets[target_bucket_index].head; node; node = node->next_)
				if (node->hash_cache == hash && equal(node->data, value))
					return false;
			Node* new_node = make_node(hash, std::move(value));
			new_node->next_ = buckets[target_bucket_index].head;
			buckets[target_bucket_index].head = new_node;
		}
		rehash_lock.unlock();
		hash_table_size.fetch_add(1, std::memory_order_relaxed);
		maybe_rehash();
		return true;
	}

	void insert_multi(const Value& value) {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		size_t hash = hash_(value), target_bucket_index = compute_bucket_index(hash);
		{
			std::unique_lock<std::mutex> bucket_lock(buckets[target_bucket_index].access_mutex);
			Node* new_node = make_node(hash, value);
			new_node->next_ = buckets[target_bucket_index].head;
			buckets[target_bucket_index].head = new_node;
		}
		rehash_lock.unlock();
		hash_table_size.fetch_add(1, std::memory_order_relaxed);
		maybe_rehash();
	}

	void insert_multi(Value&& value) {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		size_t hash = hash_(value), target_bucket_index = compute_bucket_index(hash);
		{
			std::unique_lock<std::mutex> bucket_lock(buckets[target_bucket_index].access_mutex);
			Node* new_node = make_node(hash, std::move(value));
			new_node->next_ = buckets[target_bucket_index].head;
			buckets[target_bucket_index].head = new_node;
		}
		rehash_lock.unlock();
		hash_table_size.fetch_add(1, std::memory_order_relaxed);
		maybe_rehash();
	}

	bool erase_unique(const Value& value) {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		size_t hash = hash_(value), target_bucket_index = compute_bucket_index(hash);
		std::unique_lock<std::mutex> bucket_lock(buckets[target_bucket_index].access_mutex);
		Node** previous_ptr = &buckets[target_bucket_index].head;
		while (*previous_ptr) {
			if ((*previous_ptr)->hash_cache == hash && equal((*previous_ptr)->data, value)) {
				Node* node_to_delete = *previous_ptr;
				*previous_ptr = node_to_delete->next_;
				free_node(node_to_delete);
				hash_table_size.fetch_sub(1, std::memory_order_relaxed);
				return true;
			}
			previous_ptr = &(*previous_ptr)->next_;
		}
		return false;
	}

	size_t erase_multi(const Value& value) {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		size_t hash = hash_(value), target_bucket_index = compute_bucket_index(hash);
		size_t removed = 0;
		std::unique_lock<std::mutex> bucket_lock(buckets[target_bucket_index].access_mutex);
		Node** previous_ptr = &buckets[target_bucket_index].head;
		while (*previous_ptr) {
			if ((*previous_ptr)->hash_cache == hash && equal((*previous_ptr)->data, value)) {
				Node* node_to_delete = *previous_ptr;
				*previous_ptr = node_to_delete->next_;
				free_node(node_to_delete);
				++removed;
			}
			else
				previous_ptr = &(*previous_ptr)->next_;
		}
		hash_table_size.fetch_sub(removed, std::memory_order_relaxed);
		return removed;
	}

	void clear() noexcept {
		std::unique_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		for (size_t i = 0; i < bucket_count_; ++i) {
			std::unique_lock<std::mutex> bucket_lock(buckets[i].access_mutex);
			Node* node = buckets[i].head;
			buckets[i].head = nullptr;
			while (node) {
				Node* next = node->next_;
				free_node(node);
				node = next;
			}
		}
		hash_table_size.store(0, std::memory_order_relaxed);
	}

	template <typename Fn>
	void for_each(Fn&& visitor_fn) const {
		std::shared_lock<std::shared_mutex> rehash_lock(rehash_mtx);
		for (size_t i = 0; i < bucket_count_; ++i) {
			std::unique_lock<std::mutex> bucket_lock(buckets[i].access_mutex);
			for (Node* node = buckets[i].head; node; node = node->next_)
				visitor_fn(node->data);
		}
	}

	Alloc get_allocator() const noexcept { return Alloc(node_alloc_); }
};


// === Concurrent_unordered_map ===

template <typename Key, typename T, typename Hash = std::hash<Key>, typename Key_equal = std::equal_to<Key>>
class Concurrent_unordered_map {
public:
	using key_type = Key;
	using mapped_type = T;
	using value_type = std::pair<const Key, T>;
	using size_type = size_t;

private:
	struct Hash_by_key {
		Hash hash_by_key_;


		size_t operator()(const value_type& value) const { return hash_by_key_(value.first); }
	};

	struct Equal_by_key {
		Key_equal key_equal_;


		bool operator()(const value_type& left_pair, const value_type& right_pair) const { return key_equal_(left_pair.first, right_pair.first); }
	};


	Concurrent_hash_table<value_type, Hash_by_key, Equal_by_key> table_;


	static value_type probe(const Key& key) { return {key, T{}}; }

public:
	Concurrent_unordered_map() : table_(16, Hash_by_key{Hash{}}, Equal_by_key{Key_equal{}}) { }


	size_t size() const noexcept { return table_.size(); }

	bool empty() const noexcept { return table_.empty(); }

	void clear() noexcept { table_.clear(); }

	bool insert(const Key& key, const T& value) { return table_.insert_unique({key, value}); }

	bool insert(const Key& key, T&& value) { return table_.insert_unique({key, std::move(value)}); }

	bool insert(const value_type& key_value_pair) { return table_.insert_unique(key_value_pair); }

	bool insert(value_type&& key_value_pair) { return table_.insert_unique(std::move(key_value_pair)); }

	void insert_or_assign(const Key& key, const T& value) {
		table_.erase_unique(probe(key));
		table_.insert_unique({key, value});
	}

	bool erase(const Key& key) { return table_.erase_unique(probe(key)); }

	bool contains(const Key& key) const { return table_.contains(probe(key)); }

	std::pair<bool, T> find(const Key& key) const {
		auto [was_found, key_value_pair] = table_.find(probe(key));
		return was_found ? std::pair<bool, T>{true, key_value_pair.second} : std::pair<bool, T>{false, T{}};
	}

	template <typename Fn>
	void for_each(Fn&& visitor_fn) const {
		table_.for_each(visitor_fn);
	}

	float load_factor() const noexcept { return table_.load_factor(); }

	float max_load_factor() const noexcept { return table_.max_load_factor(); }

	void max_load_factor(float value) { table_.max_load_factor(value); }

	auto get_allocator() const noexcept { return table_.get_allocator(); }
};

template <typename Key, typename T, typename Hash = std::hash<Key>, typename Key_equal = std::equal_to<Key>>
class Concurrent_unordered_multimap {
public:
	using key_type = Key;
	using mapped_type = T;
	using value_type = std::pair<const Key, T>;
	using size_type = size_t;

private:
	struct Hash_by_key {
		Hash hash_by_key_;


		size_t operator()(const value_type& value) const { return hash_by_key_(value.first); }
	};

	struct Equal_by_key {
		Key_equal key_equal_;


		bool operator()(const value_type& left_pair, const value_type& right_pair) const { return key_equal_(left_pair.first, right_pair.first); }
	};


	Concurrent_hash_table<value_type, Hash_by_key, Equal_by_key> table_;


	static value_type probe(const Key& key) { return {key, T{}}; }

public:
	Concurrent_unordered_multimap() : table_(16, Hash_by_key{Hash{}}, Equal_by_key{Key_equal{}}) { }


	size_t size() const noexcept { return table_.size(); }

	bool empty() const noexcept { return table_.empty(); }

	void clear() noexcept { table_.clear(); }

	void insert(const Key& key, const T& value) { table_.insert_multi({key, value}); }

	void insert(const Key& key, T&& value) { table_.insert_multi({key, std::move(value)}); }

	void insert(const value_type& key_value_pair) { table_.insert_multi(key_value_pair); }

	size_t erase(const Key& key) { return table_.erase_multi(probe(key)); }

	bool contains(const Key& key) const { return table_.contains(probe(key)); }

	size_t count(const Key& key) const { return table_.count(probe(key)); }

	std::pair<bool, T> find_one(const Key& key) const {
		auto [was_found, key_value_pair] = table_.find(probe(key));
		return was_found ? std::pair<bool, T>{true, key_value_pair.second} : std::pair<bool, T>{false, T{}};
	}

	template <typename Fn>
	void for_each(Fn&& visitor_fn) const {
		table_.for_each(visitor_fn);
	}

	float load_factor() const noexcept { return table_.load_factor(); }

	float max_load_factor() const noexcept { return table_.max_load_factor(); }

	void max_load_factor(float value) { table_.max_load_factor(value); }

	auto get_allocator() const noexcept { return table_.get_allocator(); }
};


// === Concurrent_unordered_set ===

template <typename Key, typename Hash = std::hash<Key>, typename Key_equal = std::equal_to<Key>>
class Concurrent_unordered_set {
public:
	using key_type = Key;
	using value_type = Key;
	using size_type = size_t;

private:
	Concurrent_hash_table<Key, Hash, Key_equal> table_;

public:
	Concurrent_unordered_set() : table_(16, Hash{}, Key_equal{}) { }


	size_t size() const noexcept { return table_.size(); }

	bool empty() const noexcept { return table_.empty(); }

	void clear() noexcept { table_.clear(); }

	bool insert(const Key& key) { return table_.insert_unique(key); }

	bool insert(Key&& key) { return table_.insert_unique(std::move(key)); }

	bool erase(const Key& key) { return table_.erase_unique(key); }

	bool contains(const Key& key) const { return table_.contains(key); }

	template <typename Fn>
	void for_each(Fn&& visitor_fn) const {
		table_.for_each(visitor_fn);
	}

	float load_factor() const noexcept { return table_.load_factor(); }

	float max_load_factor() const noexcept { return table_.max_load_factor(); }

	void max_load_factor(float value) { table_.max_load_factor(value); }

	auto get_allocator() const noexcept { return table_.get_allocator(); }
};

template <typename Key, typename Hash = std::hash<Key>, typename Key_equal = std::equal_to<Key>>
class Concurrent_unordered_multiset {
public:
	using key_type = Key;
	using value_type = Key;
	using size_type = size_t;

private:
	Concurrent_hash_table<Key, Hash, Key_equal> table_;

public:
	Concurrent_unordered_multiset() : table_(16, Hash{}, Key_equal{}) { }


	size_t size() const noexcept { return table_.size(); }

	bool empty() const noexcept { return table_.empty(); }

	void clear() noexcept { table_.clear(); }

	void insert(const Key& key) { table_.insert_multi(key); }

	void insert(Key&& key) { table_.insert_multi(std::move(key)); }

	size_t erase(const Key& key) { return table_.erase_multi(key); }

	bool contains(const Key& key) const { return table_.contains(key); }

	size_t count(const Key& key) const { return table_.count(key); }

	template <typename Fn>
	void for_each(Fn&& visitor_fn) const {
		table_.for_each(visitor_fn);
	}

	float load_factor() const noexcept { return table_.load_factor(); }

	float max_load_factor() const noexcept { return table_.max_load_factor(); }

	void max_load_factor(float value) { table_.max_load_factor(value); }

	auto get_allocator() const noexcept { return table_.get_allocator(); }
};


// === Parallel free functions for Vector ===

namespace parallel_detail {
	inline size_t nthreads(size_t element_count) {
		size_t hardware_thread_count = std::thread::hardware_concurrency();
		if (hardware_thread_count == 0)
			hardware_thread_count = 2;
		return element_count < hardware_thread_count ? element_count : hardware_thread_count;
	}

	inline size_t chunk_start(size_t element_count, size_t total_thread_count, size_t i) {
		return (element_count / total_thread_count) * i + std::min(i, element_count % total_thread_count);
	}

	inline size_t chunk_end(size_t element_count, size_t total_thread_count, size_t i) {
		return chunk_start(element_count, total_thread_count, i + 1);
	}
} // namespace parallel_detail

template <typename T, typename Alloc, typename Compare = std::less<T>>
void parallel_sort(Vector<T, Alloc>& value, Compare cmp = Compare{}) {
	size_t element_count = value.size();
	if (element_count <= 1)
		return;
	T* pointer = value.data();
	size_t thread_count = parallel_detail::nthreads(element_count);
	if (thread_count <= 1 || element_count < 512) {
		std::sort(pointer, pointer + element_count, cmp);
		return;
	}

	Vector<std::thread> thread;
	thread.reserve(thread_count);
	for (size_t thread_index = 0; thread_index < thread_count; ++thread_index) {
		size_t chunk_begin = parallel_detail::chunk_start(element_count, thread_count, thread_index);
		size_t chunk_end = parallel_detail::chunk_end(element_count, thread_count, thread_index);
		thread.push_back(std::thread([pointer, chunk_begin, chunk_end, &cmp] { std::sort(pointer + chunk_begin, pointer + chunk_end, cmp); }));
	}
	for (auto& worker_thread : thread)
		worker_thread.join();

	size_t step = 1;
	while (step < thread_count) {
		for (size_t thread_index = 0; thread_index + step < thread_count; thread_index += step * 2) {
			size_t merge_left_index = parallel_detail::chunk_start(element_count, thread_count, thread_index);
			size_t merge_middle_index = parallel_detail::chunk_end(element_count, thread_count, thread_index + step - 1);
			size_t merge_right_index = parallel_detail::chunk_end(element_count, thread_count, std::min(thread_index + step * 2, thread_count) - 1);
			std::inplace_merge(pointer + merge_left_index, pointer + merge_middle_index, pointer + merge_right_index, cmp);
		}
		step *= 2;
	}
}

template <typename T, typename Alloc, typename Fn>
void parallel_for_each(Vector<T, Alloc>& value, Fn fn) {
	size_t element_count = value.size();
	if (element_count == 0)
		return;

	T* pointer = value.data();
	size_t thread_count = parallel_detail::nthreads(element_count);
	Vector<std::thread> thread;
	thread.reserve(thread_count);

	for (size_t thread_index = 0; thread_index < thread_count; ++thread_index) {
		size_t chunk_begin = parallel_detail::chunk_start(element_count, thread_count, thread_index);
		size_t chunk_end = parallel_detail::chunk_end(element_count, thread_count, thread_index);
		thread.push_back(std::thread([pointer, chunk_begin, chunk_end, &fn] {
			for (size_t i = chunk_begin; i < chunk_end; ++i)
				visitor_fn(pointer[i]);
		}));
	}
	for (auto& worker_thread : thread)
		worker_thread.join();
}

template <typename T, typename Alloc, typename Predicate>
size_t parallel_count_if(const Vector<T, Alloc>& value, Predicate pred) {
	size_t element_count = value.size();
	if (element_count == 0)
		return 0;

	const T* pointer = value.data();
	size_t thread_count = parallel_detail::nthreads(element_count);
	Vector<size_t> counts;
	counts.resize(thread_count);
	Vector<std::thread> thread;
	thread.reserve(thread_count);

	for (size_t thread_index = 0; thread_index < thread_count; ++thread_index) {
		size_t chunk_begin = parallel_detail::chunk_start(element_count, thread_count, thread_index);
		size_t chunk_end = parallel_detail::chunk_end(element_count, thread_count, thread_index);
		thread.push_back(std::thread([pointer, chunk_begin, chunk_end, &pred, &counts, thread_index] {
			size_t match_count = 0;
			for (size_t i = chunk_begin; i < chunk_end; ++i)
				if (pred(pointer[i]))
					++match_count;
			counts[thread_index] = match_count;
		}));
	}
	for (auto& worker_thread : thread)
		worker_thread.join();
	size_t total = 0;
	for (size_t thread_index = 0; thread_index < thread_count; ++thread_index)
		total += counts[thread_index];
	return total;
}

template <typename T, typename Alloc, typename Predicate>
typename Vector<T, Alloc>::iterator parallel_find_if(Vector<T, Alloc>& value, Predicate pred) {
	size_t element_count = value.size();
	if (element_count == 0)
		return value.end();
	T* pointer = value.data();
	size_t thread_count = parallel_detail::nthreads(element_count);
	std::atomic<size_t> found{element_count};
	Vector<std::thread> thread;
	thread.reserve(thread_count);
	for (size_t thread_index = 0; thread_index < thread_count; ++thread_index) {
		size_t chunk_begin = parallel_detail::chunk_start(element_count, thread_count, thread_index);
		size_t chunk_end = parallel_detail::chunk_end(element_count, thread_count, thread_index);
		thread.push_back(std::thread([pointer, chunk_begin, chunk_end, &pred, &found] {
			for (size_t i = chunk_begin; i < chunk_end; ++i) {
				if (found.load(std::memory_order_relaxed) <= i)
					return;
				if (pred(pointer[i])) {
					size_t previous_found_index = found.load();
					while (i < previous_found_index && !found.compare_exchange_weak(previous_found_index, i, std::memory_order_relaxed)) { }
					return;
				}
			}
		}));
	}
	for (auto& worker_thread : thread)
		worker_thread.join();
	size_t found_index = found.load();
	return found_index < element_count ? value.begin() + ptrdiff_t(found_index) : value.end();
}

template <typename T, typename Alloc, typename Predicate>
typename Vector<T, Alloc>::const_iterator parallel_find_if(const Vector<T, Alloc>& value, Predicate pred) {
	size_t element_count = value.size();
	if (element_count == 0)
		return value.end();
	const T* pointer = value.data();
	size_t thread_count = parallel_detail::nthreads(element_count);
	std::atomic<size_t> found{element_count};
	Vector<std::thread> thread;
	thread.reserve(thread_count);
	for (size_t thread_index = 0; thread_index < thread_count; ++thread_index) {
		size_t chunk_begin = parallel_detail::chunk_start(element_count, thread_count, thread_index);
		size_t chunk_end = parallel_detail::chunk_end(element_count, thread_count, thread_index);
		thread.push_back(std::thread([pointer, chunk_begin, chunk_end, &pred, &found] {
			for (size_t i = chunk_begin; i < chunk_end; ++i) {
				if (found.load(std::memory_order_relaxed) <= i)
					return;
				if (pred(pointer[i])) {
					size_t previous_found_index = found.load();
					while (i < previous_found_index && !found.compare_exchange_weak(previous_found_index, i, std::memory_order_relaxed)) { }
					return;
				}
			}
		}));
	}
	for (auto& worker_thread : thread)
		worker_thread.join();
	size_t found_index = found.load();
	return found_index < element_count ? value.begin() + ptrdiff_t(found_index) : value.end();
}

template <typename T, typename Alloc, typename Predicate>
bool parallel_any_of(const Vector<T, Alloc>& value, Predicate pred) {
	return parallel_find_if(value, pred) != value.end();
}

template <typename T, typename Alloc, typename Predicate>
bool parallel_all_of(const Vector<T, Alloc>& value, Predicate pred) {
	return parallel_find_if(value, [&pred](const T& x) { return !pred(x); }) == value.end();
}

template <typename T, typename Alloc, typename BinaryOp = std::plus<T>>
T parallel_reduce(const Vector<T, Alloc>& value, T init = T{}, BinaryOp binary_operation = BinaryOp{}) {
	size_t element_count = value.size();
	if (element_count == 0)
		return init;
	const T* pointer = value.data();
	size_t thread_count = parallel_detail::nthreads(element_count);
	Vector<T> partials(thread_count);
	Vector<std::thread> thread;
	thread.reserve(thread_count);
	for (size_t thread_index = 0; thread_index < thread_count; ++thread_index) {
		size_t chunk_begin = parallel_detail::chunk_start(element_count, thread_count, thread_index);
		size_t chunk_end = parallel_detail::chunk_end(element_count, thread_count, thread_index);
		thread.push_back(std::thread([pointer, chunk_begin, chunk_end, &binary_operation, &partials, thread_index] {
			T partial_accumulator{};
			for (size_t i = chunk_begin; i < chunk_end; ++i)
				partial_accumulator = binary_operation(partial_accumulator, pointer[i]);
			partials[thread_index] = partial_accumulator;
		}));
	}
	for (auto& worker_thread : thread)
		worker_thread.join();
	T result = init;
	for (size_t thread_index = 0; thread_index < thread_count; ++thread_index)
		result = binary_operation(result, partials[thread_index]);
	return result;
}