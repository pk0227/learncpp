// 20_cmath_constexpr_portability.cpp
// Demonstrates a portability trap: <cmath> functions in constant expressions.
//
// - In standard C++ up to C++23, std::sqrt, std::pow, std::sin, ... are NOT constexpr.
//   (C++23, P0533, made only some simple ones constexpr: std::abs, std::fmin, std::floor, ...
//    C++26 extends this further.)
// - GCC treats many math functions as built-ins and folds them at compile-time anyway, so
//   "constexpr double r{ std::sqrt(2.0) };" COMPILES on GCC, even with -pedantic-errors.
//   Clang and MSVC reject it. Code that relies on it is not portable.
// - Portable fix: write the computation as your own constexpr function
//   (here: Newton's method for square roots).
#include <cmath>
#include <iostream>

constexpr double constexprSqrt(double x)
{
    if (x < 0)
        return -1.0;              // keep the example simple: no NaN handling
    if (x == 0)
        return 0.0;
    double guess{ x };
    for (int i{ 0 }; i < 60; ++i)
        guess = 0.5 * (guess + x / guess);
    return guess;
}

int main()
{
    constexpr double portable{ constexprSqrt(2.0) };   // standard C++: works on every compiler
    static_assert(portable > 1.4142 && portable < 1.4143);

    // constexpr double gccOnly{ std::sqrt(2.0) };     // compiles on GCC only (non-standard extension)

    std::cout.precision(15);
    std::cout << portable << ' ' << std::sqrt(2.0) << '\n';   // same value; std::sqrt here runs at runtime
    return 0;
}
