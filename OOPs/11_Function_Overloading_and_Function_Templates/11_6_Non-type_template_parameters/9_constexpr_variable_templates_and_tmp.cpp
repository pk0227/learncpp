// 11_6_Non-type_template_parameters/9_constexpr_variable_templates_and_tmp.cpp
// Demonstrates constexpr variable templates, and template metaprogramming (TMP) vs constexpr functions.
//
// Variable templates (C++14): a template that defines a family of VARIABLES, usually constexpr:
//     template <typename T> constexpr T pi{ static_cast<T>(3.14159265358979L) };
//     pi<double>, pi<float>, pi<int> are separate compile-time constants.
// The standard library's "_v" helpers are inline constexpr variable templates (C++17):
//     std::is_same_v<A, B>  ==  std::is_same<A, B>::value
//
// Before constexpr functions became powerful (C++14), compile-time computation was written as
// template metaprogramming: recursive class templates with a specialization as the base case.
// A constexpr function does the same work in ordinary code, is easier to read and debug, and can
// also run at runtime. Prefer constexpr functions; TMP is still needed for computing TYPES.
#include <iostream>
#include <type_traits>

template <typename T>
constexpr T pi{ static_cast<T>(3.14159265358979323846L) };   // variable template

template <int N>                                              // TMP: recursion through instantiation
struct Factorial { static constexpr int value{ N * Factorial<N - 1>::value }; };
template <>
struct Factorial<0> { static constexpr int value{ 1 }; };    // base case = explicit specialization

constexpr int factorial(int n)                                // the modern equivalent
{
    int result{ 1 };
    for (int i{ 2 }; i <= n; ++i)
        result *= i;
    return result;
}

template <int N>
constexpr int timesTwo() { return 2 * N; }                    // NTTP used inside a constexpr function

int main()
{
    static_assert(pi<int> == 3);
    static_assert(pi<double> > 3.14159 && pi<double> < 3.14160);
    static_assert(std::is_same_v<decltype(pi<float>), const float>);

    static_assert(Factorial<5>::value == 120);
    static_assert(factorial(5) == 120);                       // same result, ordinary code
    static_assert(timesTwo<21>() == 42);

    int n{ 6 };
    std::cout << pi<double> << ' ' << Factorial<6>::value << ' ' << factorial(n) << '\n';
    // Factorial<n>::value;           // ERROR: TMP only works with constants (n is a runtime value)
    return 0;
}
