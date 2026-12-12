// 13_8_Struct_miscellany/4_constexpr_structs_and_layout_checks.cpp
// Demonstrates constexpr with structs: constexpr aggregates, and compile-time checks of struct layout.
//
// - An aggregate whose members are literal types is itself a literal type, so it can be a constexpr
//   variable, initialized with normal or designated (C++20) initializers. (Literal types and
//   constexpr classes in depth: Chapter 14, Section 15.)
// - Class templates work the same way: constexpr Pair p{ 1, 2.5 }; uses CTAD (C++17 with a deduction
//   guide for aggregates, automatic for aggregates since C++20).
// - sizeof, alignof and offsetof are constant expressions, so static_assert can lock down a struct's
//   memory layout (padding, see Section 13.8). If someone reorders or adds members, the build fails
//   instead of silently changing a file format or network message.
//   (The exact numbers below are for typical 64-bit platforms: 8-byte double alignment.)
// - constexpr structured bindings (constexpr auto [x, y]{ p };) are C++26; GCC 14 does not support them yet.
#include <cstddef>
#include <iostream>

struct Point
{
    int x{};
    int y{};
    int z{};
};

template <typename T, typename U>
struct Pair
{
    T first{};
    U second{};
};

struct Padded                 // 1 + 7 padding + 8 + 4 + 4 padding = 24 bytes
{
    char c{};
    double d{};
    int i{};
};

struct Reordered              // largest first: 8 + 4 + 1 + 3 padding = 16 bytes
{
    double d{};
    int i{};
    char c{};
};

int main()
{
    constexpr Point origin{};                        // all members value-initialized to 0
    constexpr Point p{ .x = 1, .z = 3 };             // C++20 designated initializers; y is 0
    static_assert(origin.x == 0 && p.y == 0 && p.z == 3);

    constexpr Pair pair{ 1, 2.5 };                   // CTAD for an aggregate (C++20)
    static_assert(pair.first == 1 && pair.second == 2.5);

    static_assert(sizeof(Padded) == 24 && alignof(Padded) == 8);
    static_assert(offsetof(Padded, d) == 8);         // 7 padding bytes after c
    static_assert(sizeof(Reordered) == 16);          // same members, less padding
    // static_assert(sizeof(Padded) == 13);          // ERROR: static assertion failed (13 = sum of member sizes, ignores padding)

    std::cout << sizeof(Padded) << ' ' << sizeof(Reordered) << ' ' << p.x + p.z << '\n';
    return 0;
}
