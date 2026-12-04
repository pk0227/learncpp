/*
 * Demonstration: constexpr local vs static constexpr local
 *
 * A constexpr local variable is still an AUTOMATIC (stack) object:
 *   - it is created every time the function runs and destroyed when the function returns
 *   - the compiler usually folds its VALUE into the code, but if you take its ADDRESS or index it
 *     with a runtime value, a real object must exist, so large tables may be rebuilt on every call
 *   - returning a pointer or reference to it gives a DANGLING pointer
 *
 * A static constexpr local variable:
 *   - exists once for the whole program, initialized at compile-time (no runtime cost, no guard)
 *   - safe to return a pointer/reference to
 *   - preferred for lookup tables inside functions
 * (A static constexpr local inside a constexpr function is allowed only since C++23.)
 */
#include <iostream>

const int* badLookup(int i)
{
    constexpr int table[5]{ 0, 1, 4, 9, 16 };
    return &table[i];               // WARNING: address of local variable returned -> dangling
}

const int* goodLookup(int i)
{
    static constexpr int table[5]{ 0, 1, 4, 9, 16 };
    return &table[i];               // OK: table lives for the whole program
}

int squareOf(int i)
{
    static constexpr int table[5]{ 0, 1, 4, 9, 16 };   // one shared table, never rebuilt
    return table[i];
}

int main()
{
    std::cout << *goodLookup(3) << ' ' << squareOf(4) << '\n';   // 9 16
    // std::cout << *badLookup(3);   // UB: dereferencing a dangling pointer
    (void)badLookup;
    return 0;
}
