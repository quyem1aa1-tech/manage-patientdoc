# Project Constraints & Prohibited Practices

This document lists all prohibited practices for the project. Violating any of these rules will result in rejection of the code.

---

### 1. Memory Management & Ownership
* **DO NOT use raw `new` or `delete`:** Manual memory allocation and deallocation (`new`, `delete`, `malloc`, `free`) are strictly forbidden. Use smart pointers (`std::unique_ptr`, `std::shared_ptr`) or RAII containers.
* **DO NOT use owning raw pointers:** Raw pointers (`T*`) must never own resources or manage object lifetimes. They can only be used as non-owning observers.
* **DO NOT allow memory leaks:** All allocated resources must be freed automatically when their owner goes out of scope.

### 2. Capacity & Growth
* **DO NOT expand memory silently:** The registry must not grow dynamically beyond its predefined capacity limit.
* **DO NOT ignore limit overflows:** The program must handle full-capacity conditions safely without crashing or corrupting memory.

### 3. Modern C++ & Code Safety
* **DO NOT allow shallow copying:** If managing resources on the heap, disable copy operations (`= delete`) or implement deep copying properly.
* **DO NOT use C-style casts:** Avoid `(int)value`. Use explicit C++ casts such as `static_cast` or `reinterpret_cast`.
* **DO NOT use `NULL` or `0` for pointers:** Use `nullptr` exclusively.
* **DO NOT create implicit single-argument constructors:** Single-argument constructors must be marked `explicit`.
* **DO NOT use `#define` for constants or logic:** Use `constexpr`, `inline constexpr`, or templates instead of preprocessor macros.

### 4. Compiler & Tooling Rules
* **DO NOT ignore compiler warnings:** The project must compile with zero warnings under `-Wall -Wextra -Wpedantic -Werror`.
* **DO NOT fail Sanitizer checks:** Code execution must not trigger any warnings or errors from AddressSanitizer (ASan) or UndefinedBehaviorSanitizer (UBSan).