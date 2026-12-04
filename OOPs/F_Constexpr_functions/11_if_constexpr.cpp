// 11_if_constexpr.cpp
// Demonstrates if constexpr (C++17): a compile-time branch.
//
// - The condition must be a constant expression (converted to bool at compile-time).
// - Inside a TEMPLATE, the branch that is not taken (the "discarded statement") is NOT
//   instantiated. Code in it only has to be syntactically valid for the current type, so each
//   branch can use operations that only some types support.
// - OUTSIDE a template, both branches are still fully checked (names must exist, types must match).
//   Only the generated code is dropped.
// - A plain "if" keeps both branches: in a template, both must compile for every type.
//
// if constexpr vs if consteval:
//   if constexpr (cond)  -> picks a branch at compile-time based on a constant condition
//   if consteval         -> picks a branch based on WHERE the function is being evaluated (C++23)
#include <iostream>
#include <string>
#include <type_traits>

template <typename T>
std::string describe(const T& value)
{
    if constexpr (std::is_integral_v<T>)
        return "integer " + std::to_string(value);       // only instantiated for integral T
    else if constexpr (std::is_floating_point_v<T>)
        return "floating " + std::to_string(value);
    else
        return "text " + std::string{ value };           // only instantiated for string-like T
    // With a plain if, describe(std::string{...}) would fail: std::to_string(std::string) does not exist.
}

template <typename T>
auto unwrap(const T& value)
{
    if constexpr (std::is_pointer_v<T>)
        return *value;          // return type deduced as the pointee type
    else
        return value;           // return type deduced as T
    // Different branches may even deduce different return types: only one branch exists per T.
}

int main()
{
    std::cout << describe(42) << '\n';
    std::cout << describe(3.5) << '\n';
    std::cout << describe(std::string{ "hello" }) << '\n';

    int x{ 7 };
    std::cout << unwrap(x) << ' ' << unwrap(&x) << '\n';   // 7 7

    // int n{ 1 };
    // if constexpr (n == 1) {}           // ERROR: n is not a constant expression
    // if constexpr (false) { undeclared(); }  // ERROR: outside a template the discarded branch is still checked
    return 0;
}
