// 11_4_Function_templates/12_if_constexpr_fixes_instantiation_errors.cpp
// Demonstrates if constexpr (C++17) as the fix for "instantiated functions may not always compile"
// (see 7_instantiated_functions_may_not_always_compile.cpp).
//
// - In a template, both branches of a plain if must compile for every type T.
// - With if constexpr, the condition is evaluated at compile-time for each instantiation, and the
//   branch that is not taken is DISCARDED: it is not instantiated for that T, so it may use
//   operations T does not support.
// - The condition must be a constant expression, usually a type trait (std::is_arithmetic_v<T>)
//   or a non-type template parameter.
// Full coverage of if constexpr: F_Constexpr_functions, Section 5.
#include <iostream>
#include <string>
#include <type_traits>

template <typename T>
T addOne(T value)
{
    if constexpr (std::is_arithmetic_v<T>)
        return value + 1;               // only instantiated for numbers
    else
        return value + "1";             // only instantiated for string-like types
    // With a plain "if", addOne(std::string) would fail: std::string + 1 does not compile.
}

template <int N>
void describe()
{
    if constexpr (N < 0)
        std::cout << N << " is negative\n";
    else if constexpr (N == 0)
        std::cout << "zero\n";
    else
        std::cout << N << " is positive\n";
}

int main()
{
    std::cout << addOne(41) << ' ' << addOne(1.5) << ' ' << addOne(std::string{ "item" }) << '\n';
    describe<-3>();
    describe<0>();
    describe<8>();
    return 0;
}
