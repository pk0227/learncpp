// 6_constexpr_and_dynamic_allocation.cpp
// Demonstrates how dynamic allocation interacts with constexpr and compile-time rules.
//
// 1. Array dimensions in new-expressions: only the FIRST (leftmost) dimension may be a runtime value.
//    Every other dimension must be a constant expression:
//        new int[x][5]      OK      (x runtime, 5 constant)
//        new int[x][4][5]   OK
//        new int[x][y]      ERROR   "array size in new-expression must be constant"
//    The length may be any integral type: new int[n] with an int n needs no static_cast and GCC gives
//    no warning (even with -Wconversion / -Wsign-conversion). Narrowing rules only apply to {} init.
// 2. C++20: new/delete may be used during constant evaluation if everything is freed before the
//    evaluation ends ("transient allocation", F_Constexpr_functions Section 8). Constant evaluation
//    also CATCHES the classic heap bugs as compile errors: delete instead of delete[], double delete,
//    use after delete, and leaks.
// 3. Placement new is not constexpr before C++26 (P2747; GCC 14 does not support it yet).
//    The C++20 constexpr alternative: std::allocator<T>::allocate + std::construct_at +
//    std::destroy_at + deallocate. This is how std::vector works at compile-time.
// 4. RAII at compile-time: constexpr constructor allocates, constexpr destructor frees (Chapter 15).
//    C++23 makes std::unique_ptr constexpr too.
// 5. void*: static_cast from void* back to the original type is allowed in constant expressions
//    only since C++26 (P2738; GCC 14 with -std=c++26).
#include <iostream>
#include <memory>

constexpr int sumWithNew(int n)
{
    int* data{ new int[n]{} };       // compile-time heap
    for (int i{ 0 }; i < n; ++i)
        data[i] = i + 1;
    int sum{ 0 };
    for (int i{ 0 }; i < n; ++i)
        sum += data[i];
    delete[] data;                   // must be freed before the evaluation ends
    return sum;
}

constexpr int wrongDelete()       { int* p{ new int[3]{} }; delete p; return 1; }               // delete vs delete[]
constexpr int doubleDelete()      { int* p{ new int{ 1 } }; delete p; delete p; return 1; }
constexpr int useAfterDelete()    { int* p{ new int{ 1 } }; delete p; return *p; }

constexpr int constructAtDemo()   // the constexpr replacement for placement new (C++20)
{
    std::allocator<int> alloc{};
    int* raw{ alloc.allocate(2) };   // raw, uninitialized storage
    std::construct_at(raw, 7);       // construct objects in it
    std::construct_at(raw + 1, 8);
    int sum{ raw[0] + raw[1] };
    std::destroy_at(raw);            // destroy them
    std::destroy_at(raw + 1);
    alloc.deallocate(raw, 2);        // free the storage
    return sum;
}

class Buffer                      // compile-time RAII
{
    int* m_data{};
public:
    constexpr explicit Buffer(int n) : m_data{ new int[n]{} } {}
    constexpr ~Buffer() { delete[] m_data; }
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    constexpr int& operator[](int i) { return m_data[i]; }
};

constexpr int raiiDemo() { Buffer b{ 3 }; b[2] = 5; return b[2]; }   // freed by ~Buffer()

#if defined(__cpp_lib_constexpr_memory) && __cpp_lib_constexpr_memory >= 202202L
constexpr int uniquePtrDemo() { auto p{ std::make_unique<int[]>(3) }; p[1] = 4; return p[1]; }   // C++23
#endif

#if defined(__cpp_constexpr) && __cpp_constexpr >= 202306L
constexpr int voidPtrDemo() { int x{ 5 }; void* v{ &x }; return *static_cast<int*>(v); }        // C++26
#endif

int main()
{
    static_assert(sumWithNew(4) == 10);
    static_assert(constructAtDemo() == 15);
    static_assert(raiiDemo() == 5);
    // static_assert(wrongDelete() == 1);      // ERROR: non-array deallocation of object allocated with array allocation
    // static_assert(doubleDelete() == 1);     // ERROR: deallocation of already deallocated storage
    // static_assert(useAfterDelete() == 1);   // ERROR: use of allocated storage after deallocation in a constant expression
#if defined(__cpp_lib_constexpr_memory) && __cpp_lib_constexpr_memory >= 202202L
    static_assert(uniquePtrDemo() == 4);
    std::cout << "C++23 constexpr std::unique_ptr: supported\n";
#endif
#if defined(__cpp_constexpr) && __cpp_constexpr >= 202306L
    static_assert(voidPtrDemo() == 5);
    std::cout << "C++26 constexpr cast from void*: supported\n";
#endif

    int x{ 3 };                      // runtime value
    auto grid{ new int[x][5]{} };    // OK: only the first dimension is a runtime value
    // int y{ 5 };
    // auto bad{ new int[x][y] };    // ERROR: array size in new-expression must be constant
    int n{ 4 };
    int* plain{ new int[n]{} };      // int length: no cast needed, no warning
    grid[2][4] = 1;
    std::cout << sumWithNew(5) << ' ' << grid[2][4] << ' ' << plain[3] << '\n';
    delete[] plain;
    delete[] grid;
    return 0;
}
