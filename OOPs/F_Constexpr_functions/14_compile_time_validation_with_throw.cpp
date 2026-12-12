// 14_compile_time_validation_with_throw.cpp
// Demonstrates using throw inside a constexpr function to validate arguments.
//
// - A throw-expression may appear in a constexpr function.
// - If it is NOT evaluated, the call can still be a constant expression.
// - If it IS evaluated during compile-time evaluation, the call is not a constant expression,
//   so the compiler reports an ERROR at the line that tried to use the bad value.
// - At runtime, the same function throws a normal exception.
// So one function gives a compile error for bad constants and an exception for bad runtime input.
// (C++26 allows exceptions to be thrown AND caught during constant evaluation, P3068.)
#include <iostream>
#include <stdexcept>

constexpr int checkedPercent(int value)
{
    if (value < 0 || value > 100)
        throw std::out_of_range{ "percent must be in [0, 100]" };
    return value;
}

int main()
{
    constexpr int ok{ checkedPercent(80) };        // fine: throw not evaluated
    // constexpr int bad{ checkedPercent(150) };   // ERROR: expression '<throw-expression>' is not a constant expression
    std::cout << "ok = " << ok << '\n';

    int input{ 150 };                              // pretend this came from the user
    try
    {
        std::cout << checkedPercent(input) << '\n';
    }
    catch (const std::out_of_range& e)
    {
        std::cout << "runtime: caught \"" << e.what() << "\"\n";
    }
    return 0;
}
