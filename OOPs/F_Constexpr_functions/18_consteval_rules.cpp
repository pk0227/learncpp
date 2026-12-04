// 18_consteval_rules.cpp
// Demonstrates the restrictions on consteval (immediate) functions (C++20).
//
// - Every call must produce a constant expression (arguments must be constant expressions).
// - consteval functions are implicitly inline, like constexpr functions.
// - Taking the ADDRESS of a consteval function is only allowed inside another immediate
//   function context: a pointer to it must never reach runtime code.
// - A consteval virtual function can only be overridden by consteval functions, and a
//   non-consteval virtual function cannot be overridden by a consteval one.
// - A constexpr function MAY call a consteval function with constant arguments (e.g. literals).
//   Passing its own parameters is an error. C++23 P2564R3 ("consteval propagation", a defect report,
//   GCC 14+) relaxes this ONLY for templated constexpr functions, lambdas, and defaulted special
//   members: those silently become immediate functions instead (see constexprTemplate below).
//   A plain (non-template) constexpr function still gets the error.
// - consteval and constexpr cannot both be applied to the same function.
#include <iostream>

consteval int square(int x) { return x * x; }

consteval int applyTwice(int x)
{
    auto fn{ &square };          // OK: inside an immediate function context
    return fn(fn(x));
}

constexpr int addSquareOfThree(int v)
{
    return square(3) + v;        // OK: square(3) has a constant argument
    // return square(v);         // ERROR: 'v' is not a constant expression (all compilers, even with P2564)
}

#if defined(__cpp_consteval) && __cpp_consteval >= 202211L
// P2564 (GCC 14+): a constexpr function TEMPLATE that calls consteval with its parameter becomes
// an immediate function itself, so it compiles, but can then only be called at compile-time.
template <typename T>
constexpr T constexprTemplate(T v) { return square(v); }
#define HAS_P2564 1
#else
#define HAS_P2564 0
#endif

struct Base
{
    virtual consteval int id() const { return 1; }
};
struct Derived : Base
{
    consteval int id() const override { return 2; }   // must also be consteval
    // int id() const override { return 2; }          // ERROR: non-consteval function overriding consteval function
};

// consteval constexpr int both() { return 0; }   // ERROR: both 'constexpr' and 'consteval' specified

int main()
{
    static_assert(applyTwice(2) == 16);
    int runtime{ 5 };
    std::cout << addSquareOfThree(runtime) << '\n';   // 14: runs at runtime, square(3) was folded
    // auto p{ &square };                             // ERROR: taking address of an immediate function
    // std::cout << square(runtime);                  // ERROR: argument is not a constant expression
    constexpr Derived d{};
    std::cout << d.id() << '\n';                      // 2
#if HAS_P2564
    static_assert(constexprTemplate(4) == 16);        // compile-time: fine
    // constexprTemplate(runtime);                    // ERROR: it became an immediate function
    std::cout << "P2564 consteval propagation supported\n";
#endif
    return 0;
}
