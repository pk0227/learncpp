// 12_constexpr_and_consteval_lambdas.cpp
// Demonstrates constexpr lambdas (C++17) and consteval lambdas (C++20).
//
// - Since C++17, a lambda's call operator is IMPLICITLY constexpr whenever it satisfies the
//   constexpr function requirements. No keyword is needed.
//   (C++14: lambdas could never be used in constant expressions.)
// - The constexpr keyword after the parameter list documents the intent. If the body could never
//   be constant-evaluated, the program is ill-formed (GCC only reports it when the lambda is
//   actually used in a constant expression).
// - Captured variables can be used at compile-time if their values are constant expressions.
// - consteval after the parameter list (C++20) makes the call operator an immediate function:
//   every call must be evaluated at compile-time.
#include <array>
#include <iostream>

int main()
{
    auto square{ [](int x) { return x * x; } };          // implicitly constexpr (C++17)
    static_assert(square(4) == 16);
    std::array<int, square(3)> arr{};                    // usable as a template argument
    std::cout << "arr.size() = " << arr.size() << '\n';  // 9

    auto cube{ [](int x) constexpr { return x * x * x; } };  // explicitly constexpr
    static_assert(cube(2) == 8);

    constexpr int factor{ 3 };
    auto scale{ [factor](int x) { return x * factor; } };    // captures a constant expression
    static_assert(scale(2) == 6);

    auto twice{ [](int x) consteval { return 2 * x; } };     // C++20 consteval lambda
    static_assert(twice(5) == 10);
    std::cout << twice(21) << '\n';                          // OK: 21 is a constant expression

    int runtime{ 4 };
    std::cout << square(runtime) << '\n';                    // constexpr lambdas also run at runtime
    // std::cout << twice(runtime) << '\n';                  // ERROR: the value of 'runtime' is not usable in a constant expression
    return 0;
}
