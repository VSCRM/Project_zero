# Project_zero — C++ Advanced Practice Ecosystem

A learning-focused collection of C++ sub-projects built during the **3rd year of University studies**.
Each sub-project covers a different area of modern C++: data structures, memory management, smart pointers, and algorithms — all implemented from scratch without relying on the standard library equivalents.

The solution is a single Visual Studio `.slnx` workspace (`Project_zero.slnx`) containing five projects that can be built together.

---

## Sub-projects

| Project       | Description                                                                          | README                                                                           |
| ------------- | ------------------------------------------------------------------------------------ | -------------------------------------------------------------------------------- |
| ADT           | Abstract Data Types — linked lists, trees, maps, hash tables, thread-safe containers | [ADT/ADT_README.md](./ADT/ADT_README.md)                                         |
| Allocator     | Custom memory allocators — pool, monotonic, stack, segregated, debug                 | [Allocator/Allocator_README.md](./Allocator/Allocator_README.md)                 |
| My_algorithms | Sorting and searching algorithms with async/multi-threading support                  | [My_algorithms/My_algorithms_README.md](./My_algorithms/My_algorithms_README.md) |
| Smart_ptr     | Custom smart pointers built as a DLL — Auto, Unique, Shared, Weak                    | [Smart_ptr/Smart_ptr_README.md](./Smart_ptr/Smart_ptr_README.md)                 |
| Testing       | Console test runner that exercises all of the above                                  | [Testing/Testing_README.md](./Testing/Testing_README.md)                         |

---

## Releases / Ready-to-use Binaries

> Pre-built **x64 Release** binaries. No compilation needed — just download and run.
> All files are attached to the [**Latest Release →**](https://github.com/VSCRM/Project_zero/releases/latest)

| File                | Download                                                                                       | Description                                            |
| ------------------- | ---------------------------------------------------------------------------------------------- | ------------------------------------------------------ |
| `ADT.lib`           | [⬇ Download](https://github.com/VSCRM/Project_zero/releases/latest/download/ADT.lib)           | Static library for abstract data types                 |
| `Allocator.lib`     | [⬇ Download](https://github.com/VSCRM/Project_zero/releases/latest/download/Allocator.lib)     | Static library for custom allocators                   |
| `My_algorithms.lib` | [⬇ Download](https://github.com/VSCRM/Project_zero/releases/latest/download/My_algorithms.lib) | Static library for algorithms                          |
| `Smart_ptr.dll`     | [⬇ Download](https://github.com/VSCRM/Project_zero/releases/latest/download/Smart_ptr.dll)     | Dynamic library for smart pointers                     |
| `Smart_ptr.lib`     | [⬇ Download](https://github.com/VSCRM/Project_zero/releases/latest/download/Smart_ptr.lib)     | Import library for linking against `Smart_ptr.dll`     |
| `Testing.exe`       | [⬇ Download](https://github.com/VSCRM/Project_zero/releases/latest/download/Testing.exe)       | Main test runner — run from a terminal or double-click |

> **Note:** `Smart_ptr.dll` must be placed in the same directory as any executable that uses it (including `Testing.exe`).

---

## Requirements

- **Windows** (MSVC / Visual Studio 2026 recommended)
- **C++20** or later (`/std:c++20`)
- **x64** platform target

---

## Credits & Thanks

- **[Blogan](https://www.youtube.com/watch?v=jjcTbca0whs&list=PLiPRE8VmJzOpn6PzYf0higmCEyGzo2A5g&index=1)** — The C++ video course that served as the foundation and inspiration for this entire project. Huge thanks for making complex topics approachable.
- **[cppreference.com](https://en.cppreference.com)** — The go-to C++ reference, used constantly throughout development.

---

## License

This project is licensed under the [MIT License](./LICENSE).
