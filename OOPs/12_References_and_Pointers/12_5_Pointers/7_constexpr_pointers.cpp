// 12_5_Pointers/7_constexpr_pointers.cpp
// Demonstrates constexpr pointers: what constexpr applies to, and which addresses are allowed.
//
// 1. constexpr applies to the POINTER itself (top-level), never to what it points to:
//        constexpr int* p{ &g };          // p has type int* const   (pointee is still modifiable)
//        constexpr const int* q{ &gc };   // q has type const int* const
//    To make the pointee const, write const as usual.
// 2. The address must be a constant expression: the address of an object with STATIC storage
//    duration (global, static local, static member, string literal), the address of a function,
//    or nullptr. The address of a local (stack) variable is only known at runtime: error.
// 3. Dereferencing a constexpr pointer in a constant expression requires the POINTED-TO object to
//    be usable in constant expressions (constexpr, or const int with a constant initializer).
//    A constexpr pointer to a plain int global is fine, but *p is not a compile-time value.
// 4. Pointer arithmetic is allowed within an array and to one-past-the-end. Dereferencing
//    one-past-the-end, or comparing unrelated objects' addresses with <, is not a constant
//    expression. (Forming a pointer FURTHER past the end is also not allowed by the standard,
//    but GCC 11 and 14 do not diagnose that case.)
// 5. Inside a constexpr function being evaluated at compile-time, ordinary (non-constexpr)
//    pointers to local variables are fine: they live entirely inside the evaluation.
#include <iostream>
#include <type_traits>

int g_counter{ 0 };
const int g_limit{ 100 };
constexpr int g_squares[4]{ 0, 1, 4, 9 };

constexpr int square(int x) { return x * x; }

constexpr int* p{ &g_counter };                  // constexpr pointer to a non-const global
constexpr const int* q{ &g_limit };              // constexpr pointer to const
constexpr const char* name{ "abc" };             // string literals have static storage
constexpr int (*fp)(int){ &square };             // constexpr function pointer
constexpr int* none{ nullptr };

static_assert(std::is_same_v<decltype(p), int* const>);        // constexpr made the POINTER const
static_assert(std::is_same_v<decltype(q), const int* const>);

constexpr int sumThroughPointer()
{
    int local[3]{ 1, 2, 3 };
    int* it{ local };            // ordinary pointer to a local: fine inside constant evaluation
    int sum{ 0 };
    for (int i{ 0 }; i < 3; ++i)
        sum += *it++;
    return sum;
}

int main()
{
    *p = 5;                                      // OK: the pointee is not const
    // p = nullptr;                              // ERROR: assignment of read-only variable 'p'
    static_assert(*q == 100);                    // OK: g_limit is const int with a constant initializer
    // static_assert(*p == 5);                   // ERROR: g_counter is not usable in a constant expression
    static_assert(name[1] == 'b');
    static_assert(fp(4) == 16);                  // call through a constexpr function pointer
    static_assert(none == nullptr);

    constexpr const int* second{ g_squares + 2 };    // arithmetic inside the array
    constexpr const int* end{ g_squares + 4 };       // one-past-the-end: allowed to form
    static_assert(*second == 4 && end - second == 2);
    // static_assert(*end == 0);                     // ERROR: dereferencing one-past-the-end

    static int s_local{ 7 };
    constexpr int* toStatic{ &s_local };         // static local: address is a constant
    int local{ 3 };
    // constexpr int* toLocal{ &local };         // ERROR: '& local' is not a constant expression
    // constexpr bool order{ &g_counter < &s_local };   // ERROR: comparing unrelated addresses is not a constant expression

    static_assert(sumThroughPointer() == 6);
    std::cout << g_counter << ' ' << *toStatic << ' ' << local << ' ' << name << '\n';
    return 0;
}
