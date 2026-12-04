/*
 * Demonstration: Compile-time evaluation turns undefined behavior into a compile error.
 *
 * At runtime, signed overflow, division by zero, out-of-bounds access, reading an uninitialized
 * variable, or an oversized shift are undefined behavior (UB): the program may crash, print
 * garbage, or appear to work.
 * During compile-time evaluation, the standard requires the compiler to REJECT core-language UB:
 * an expression with UB is simply not a constant expression.
 *
 * So: "constexpr int x{ f(args) };" or "static_assert(f(args) == expected);" doubles as a free
 * UB checker for that call. This is one reason to test constexpr functions in a constant context.
 *
 * LIMIT: only core-language UB is guaranteed to be caught. Violating a standard library
 * precondition (e.g. an out-of-range std::vector::operator[] index) is not required to be
 * diagnosed, although many implementations do catch it.
 *
 * Uncomment one line at a time to see each compile error.
 */
#include <climits>
#include <iostream>

constexpr int add(int a, int b) { return a + b; }
constexpr int divide(int a, int b) { return a / b; }
constexpr int elementAt(int index)
{
    int arr[3]{ 10, 20, 30 };
    return arr[index];
}
constexpr int readUninitialized()
{
    int x;            // allowed in a constexpr function since C++20...
    return x;         // ...but READING it during constant evaluation is an error
}

int main()
{
    constexpr int ok{ add(1, 2) };                // fine: no UB
    // constexpr int a{ add(INT_MAX, 1) };        // ERROR: overflow in constant expression
    // constexpr int b{ divide(1, 0) };           // ERROR: '(1 / 0)' is not a constant expression
    // constexpr int c{ elementAt(3) };           // ERROR: array subscript value '3' is outside the bounds
    // constexpr int d{ readUninitialized() };    // ERROR: the value of 'x' is not usable in a constant expression
    // constexpr int e{ 1 << 40 };                // ERROR: shift count >= width of type

    int runtimeIndex{ 1 };
    std::cout << ok << ' ' << elementAt(runtimeIndex) << '\n';   // runtime call: NOT checked
    // elementAt(3) here would be silent UB at runtime. Only the compile-time path is checked.
    return 0;
}
