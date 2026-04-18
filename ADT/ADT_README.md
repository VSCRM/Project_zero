# ADT — Abstract Data Types

Part of [Project_zero](../README.md).

A header-only static library implementing a wide range of container data structures from scratch, including thread-safe and concurrent variants.

---

## Features

**Sequential containers**
- `Forward_list<T>` — singly-linked list with full allocator support
- `List<T>` — doubly-linked list
- `Deque<T>` — double-ended queue with block-based storage
- `Vector<T>` — dynamic array; includes a `Vector<bool>` specialization
- `Stack<T>` — LIFO adapter
- `Queue<T>` — FIFO adapter

**Tree-based containers**
- `Binary_tree<T>` — binary search tree with traversal iterators

**Ordered associative containers**
- `Map<K, V>` / `Multimap<K, V>`
- `Set<T>` / `Multiset<T>`

**Hash-based containers**
- `Hash_table<K, V>` — base hash table implementation
- `Unordered_map<K, V>` / `Unordered_multimap<K, V>`
- `Unordered_set<T>` / `Unordered_multiset<T>`

**Thread-safe / concurrent containers**
- `Thread_safe<Container>` — generic mutex-guarded wrapper for any container above
- `Concurrent_hash_table<K, V>`
- `Concurrent_unordered_map<K, V>` / `Concurrent_unordered_multimap<K, V>`
- `Concurrent_unordered_set<T>` / `Concurrent_unordered_multiset<T>`

**Parallel free functions** for `Vector<T>` (parallel fill, sort, find, etc.)

All containers accept a custom allocator as a template parameter where applicable.

---

## Setup & Linking

**1. Include the header**

Copy `ADT.h` into your project (or add the `ADT/` folder to your include path) and add:

```cpp
#include "ADT.h"
```

**2. Link the static library**

In Visual Studio:
- Right-click your project → **Properties**
- **Linker → Input → Additional Dependencies** → add `ADT.lib`
- **Linker → General → Additional Library Directories** → add the path to `x64/Release/`

Or pass it directly to the compiler:
```
cl your_file.cpp /I path\to\ADT ADT.lib /std:c++20
```

---

## Quick Start

```cpp
#include "ADT.h"
#include <iostream>

int main() {
    // Doubly-linked list
    List<int> lst = {3, 1, 4, 1, 5, 9};
    lst.push_back(2);
    lst.push_front(0);

    for (auto& x : lst)
        std::cout << x << " ";
    std::cout << "\n";

    // Unordered map
    Unordered_map<std::string, int> scores;
    scores["Alice"] = 95;
    scores["Bob"]   = 87;
    std::cout << "Alice: " << scores["Alice"] << "\n";

    // Thread-safe vector
    Thread_safe<Vector<int>> safe_vec;
    safe_vec->push_back(42);
}
```
