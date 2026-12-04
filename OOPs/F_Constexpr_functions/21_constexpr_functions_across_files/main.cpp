// 21_constexpr_functions_across_files/main.cpp
// Demonstrates sharing a constexpr function across .cpp files.
// Build both files together, e.g.: g++ -std=c++20 main.cpp other.cpp
// (or the "Build and Run all cpp files in folder" VS Code task).
//
// WHY NOT just forward-declare it?
//   // main.cpp                         // other.cpp
//   constexpr int twice(int x);         constexpr int twice(int x) { return 2 * x; }
//   int main() { return twice(4); }
// This is ill-formed: twice is inline, so it must be defined in main.cpp too.
// GCC warns "inline function 'constexpr int twice(int)' used but never defined", and linking
// FAILS with "undefined reference to twice(int)" whenever other.cpp does not happen to emit
// an out-of-line copy (always at -O2, and at -O0 if other.cpp never calls twice itself).
// It may appear to work in one build and break in the next. Always define constexpr functions
// in a header.
#include "constexpr_math.h"
#include <iostream>

int main()
{
    static_assert(twice(21) == 42);               // compile-time: the definition is visible here
    int v{ 5 };
    std::cout << twice(v) << ' ' << twiceFromOtherFile(v) << '\n';   // 10 10
    return 0;
}
