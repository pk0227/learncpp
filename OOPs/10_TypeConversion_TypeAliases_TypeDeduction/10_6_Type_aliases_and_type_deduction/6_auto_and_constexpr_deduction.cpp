// 10_6_Type_aliases_and_type_deduction/6_auto_and_constexpr_deduction.cpp
// Demonstrates how auto, constexpr auto and decltype(auto) interact with constexpr.
//
// - constexpr is NOT part of a type. It is a property of the declaration (compile-time initializer,
//   implicitly const). So it is never "deduced" and never copied by auto.
// - auto x{ c };            : drops top-level const          -> plain T, an ordinary runtime variable
// - const auto x{ c };      : const T, but still not a compile-time constant unless the initializer is
//                             constant (then integral types become usable in constant expressions)
// - constexpr auto x{ c };  : const T, and the initializer MUST be a constant expression
// - decltype(auto) x{ c };  : keeps the declared type of c exactly: const T (still not constexpr)
// - constexpr auto f(...)   : a constexpr function whose return type is deduced (C++14)
// - Type aliases are just other names: constexpr works the same on an alias.
#include <iostream>
#include <type_traits>

constexpr int c{ 5 };
using Meters = double;

constexpr auto twice(int x) { return 2 * x; }      // deduced return type: int

int main()
{
    auto a{ c };
    const auto b{ c };
    constexpr auto d{ c };
    decltype(auto) e{ c };
    constexpr Meters m{ 1.5 };

    static_assert(std::is_same_v<decltype(c), const int>);   // constexpr -> const int
    static_assert(std::is_same_v<decltype(a), int>);         // const dropped
    static_assert(std::is_same_v<decltype(b), const int>);
    static_assert(std::is_same_v<decltype(d), const int>);
    static_assert(std::is_same_v<decltype(e), const int>);   // exact declared type kept
    static_assert(std::is_same_v<decltype(m), const double>);
    static_assert(twice(d) == 10);

    a = 7;                                  // a is an ordinary variable
    // static_assert(a == 7);               // ERROR: the value of 'a' is not usable in a constant expression
    // constexpr auto f{ a };               // ERROR: the value of 'a' is not usable in a constant expression

    std::cout << a << ' ' << b << ' ' << d << ' ' << e << ' ' << m << ' ' << twice(a) << '\n';
    return 0;
}
