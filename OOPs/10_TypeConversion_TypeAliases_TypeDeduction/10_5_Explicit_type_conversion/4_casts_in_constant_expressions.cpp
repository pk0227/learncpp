// 10_5_Explicit_type_conversion/4_casts_in_constant_expressions.cpp
// Demonstrates which casts may be used in constant expressions, and std::bit_cast (C++20).
//
//   static_cast       : allowed (the conversion itself happens at compile-time here)
//   C-style cast      : allowed when it resolves to a static_cast / const_cast; never when it would
//                       need a reinterpret_cast
//   const_cast        : allowed, but MODIFYING an object that was created const is still undefined
//                       behavior, which constant evaluation rejects ("modifying a const object")
//   dynamic_cast      : allowed since C++20 (polymorphic types, see F_Constexpr_functions file 13)
//   reinterpret_cast  : NEVER allowed in a constant expression
//
// std::bit_cast<To>(from) (C++20, <bit>) copies the object representation (the raw bits) of one
// trivially copyable type into another of the SAME size. It is the portable, constexpr-safe
// replacement for type-punning tricks (reinterpret_cast, unions, memcpy).
// Note: static_cast is CHECKED at compile-time, but outside constant expressions the conversion
// itself runs at runtime like any other expression.
#include <bit>
#include <cstdint>
#include <iostream>

constexpr int truncated{ static_cast<int>(3.9) };      // static_cast: fine
constexpr int cStyle{ (int)7.8 };                      // C-style cast acting as static_cast: fine

constexpr int constCastOk()
{
    int value{ 1 };                    // created NON-const
    const int& view{ value };
    const_cast<int&>(view) = 5;        // legal: the object itself is not const
    return value;
}

constexpr std::uint32_t floatBits{ std::bit_cast<std::uint32_t>(1.0f) };   // IEEE-754 bits of 1.0f
constexpr float back{ std::bit_cast<float>(floatBits) };                    // and back again

int main()
{
    static_assert(truncated == 3 && cStyle == 7);
    static_assert(constCastOk() == 5);
    static_assert(floatBits == 0x3F80'0000u);
    static_assert(back == 1.0f);

    // constexpr float f{ 1.0f };
    // constexpr std::uint32_t bad{ *reinterpret_cast<const std::uint32_t*>(&f) };   // ERROR: 'reinterpret_cast' is not a constant expression
    // constexpr int ub = [] { const int c{ 1 }; const_cast<int&>(c) = 2; return c; }();  // ERROR: modifying a const object is not allowed in a constant expression
    // constexpr auto sizeMismatch{ std::bit_cast<std::uint64_t>(1.0f) };            // ERROR: no matching function for call to 'bit_cast<uint64_t>(float)' (sizes differ: 8 vs 4 bytes)

    std::cout << std::hex << "bits of 1.0f = 0x" << floatBits << std::dec << ", back = " << back << '\n';
    return 0;
}
