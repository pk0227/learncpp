// 5_6_constexpr_linkage_inline_constexpr/main.cpp
// Demonstrates linkage of global constexpr variables defined in a header.
// Build both files together, e.g.: g++ -std=c++17 main.cpp other.cpp
// (or the "Build and Run all cpp files in folder" VS Code task).
//
// Expected output:
//   constexpr        : same object in both files? false   (internal linkage: one copy per file)
//   inline constexpr : same object in both files? true    (inline variable: one shared copy)
#include "constants.h"
#include <iostream>

int main()
{
    std::cout << std::boolalpha
              << "constexpr        : same object in both files? "
              << (&g_internal == addrInternalFromOther()) << '\n'
              << "inline constexpr : same object in both files? "
              << (&g_inline == addrInlineFromOther()) << '\n';
    return 0;
}
