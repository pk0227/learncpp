// 17_is_constant_evaluated_pitfalls.cpp
// Demonstrates three classic std::is_constant_evaluated() pitfalls, and why C++23 if consteval exists.
//
// std::is_constant_evaluated() (C++20, <type_traits>) returns true when the call happens in a
// "manifestly constant-evaluated" context (constexpr variable initializer, static_assert, template
// argument, ... and the TRIAL evaluation of const-integral / static-storage initializers).
// It returns false everywhere else, EVEN IF the optimizer folds the call at compile-time.
//
// Pitfall 1: if constexpr (std::is_constant_evaluated())
//   The condition of if constexpr is itself a manifestly constant-evaluated context, so the call
//   is ALWAYS true. The runtime branch is dead code. GCC warns: "always evaluates to true".
//   Always write a plain if:  if (std::is_constant_evaluated())
//
// Pitfall 2: the trial evaluation surprise
//   For a const integral variable (or a global/static), the compiler first tries the initializer
//   as a constant expression with is_constant_evaluated() == true. If that attempt fails, it
//   initializes the variable at runtime, where is_constant_evaluated() == false. The two attempts
//   can take DIFFERENT branches, so the result may be surprising (see 'a' below).
//
// Pitfall 3: consteval functions cannot be called with parameters inside
//   if (std::is_constant_evaluated()) { ... }, because the function is still an ordinary constexpr
//   function there and its parameters are not constant expressions.
//   C++23 if consteval fixes this: its first branch is an "immediate function context", so
//   consteval calls with parameters are allowed there. (if consteval needs GCC 12+.)
#include <iostream>
#include <type_traits>

int y{ 0 };
const int a{ std::is_constant_evaluated() ? y : 1 };
// Trial (true):  reads y, which is not a constant expression -> trial fails
// Runtime (false): picks 1
// So a == 1, although "y" appears in the true branch.

consteval int square(int x) { return x * x; }

constexpr int squareAnywhere(int n)
{
    if (std::is_constant_evaluated())
        return n * n;
        // return square(n);   // ERROR: 'n' is not a constant expression
    return n * n;
}
// C++23 version: compiled only where if consteval is supported (GCC 12+ with -std=c++23)
#if defined(__cpp_if_consteval) && __cpp_if_consteval >= 202106L
constexpr int squareAnywhere23(int n)
{
    if consteval { return square(n); }   // OK: immediate function context
    else         { return n * n; }
}
#endif

constexpr int pitfall1()
{
    if constexpr (std::is_constant_evaluated())   // WARNING: always true
        return 1;
    else
        return 0;                                  // dead code
}

int main()
{
    std::cout << "a = " << a << '\n';                          // 1
    int r{ pitfall1() };                                       // runtime call...
    std::cout << "pitfall1() at runtime = " << r << '\n';      // ...still returns 1
    static_assert(squareAnywhere(4) == 16);
    std::cout << square(5) << '\n';
#if defined(__cpp_if_consteval) && __cpp_if_consteval >= 202106L
    static_assert(squareAnywhere23(6) == 36);
    std::cout << "if consteval version: " << squareAnywhere23(r + 6) << '\n';   // runtime path: 49
#endif
    return 0;
}
