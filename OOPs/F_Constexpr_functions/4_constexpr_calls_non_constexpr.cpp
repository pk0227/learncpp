#include <iostream>

int getValue(int x)
{
    return x;
}

// This function can be evaluated at runtime
// When evaluated at compile-time, the function will produce a compilation error
// because the call to getValue(x) cannot be resolved at compile-time
//
// Why the "if (x < 0) return 0;" line exists:
//   Before C++23, a constexpr function was ill-formed (no diagnostic required) if NO argument values
//   could ever make a call a constant expression. foo(-1) returns 0 without calling getValue(), so at
//   least one argument value works, and foo is a valid constexpr function in C++20.
//   C++23 (P2448R2) removed that rule: "return getValue(x);" alone would be a valid constexpr function.
//   g++ 11 still rejects it (GCC 13+ implements P2448R2 for -std=c++23).
constexpr int foo(int x)
{
    if(x < 0)   return 0;       // keeps foo valid before C++23 (see note above)
    return getValue(x);         // call to non-constexpr function here
}

int main()
{
    int x{foo(5)};              // okay: will evaluate at runtime
    // constexpr int y{foo(5)}; // COMPILE ERROR: foo(5) can't evaluate at compile-time because getValue() is not constexpr

    std::cout << "Runtime evaluation: " << x << '\n';

    return 0;
}