// 27_8_Exception_specifications_n_noexcept/2_noexcept_and_constexpr.cpp
// Demonstrates how exceptions and noexcept interact with compile-time programming.
//
// 1. The noexcept OPERATOR is evaluated at compile-time: noexcept(expr) is a constant expression
//    (it can initialize a constexpr bool or feed static_assert). Its operand is NOT evaluated:
//    noexcept(bump()) never calls bump().
// 2. It only looks at DECLARATIONS, never at function bodies: noexcept(boo()) is false for
//    "void boo() {}" even though boo cannot throw, because boo is not declared noexcept.
// 3. constexpr does NOT imply noexcept: a constexpr function without noexcept is potentially
//    throwing (it may throw when called at runtime).
// 4. Conditional noexcept: noexcept(trait<T>) makes a template non-throwing exactly when the
//    operations it uses are; static_assert(std::is_nothrow_move_constructible_v<T>) ENFORCES that a
//    type's move constructor is noexcept (important for std::vector reallocation, Section 10).
// 5. Exceptions inside constexpr functions (details: F_Constexpr_functions, Section 7):
//    - a throw that is NOT evaluated is fine; an EVALUATED throw makes the call non-constant, so a
//      bad constant argument becomes a compile error while runtime calls throw normally
//    - try/catch blocks (and function-try-blocks) are allowed since C++20, as long as nothing is
//      thrown during constant evaluation
//    - throwing AND catching during constant evaluation is C++26 (P3068); GCC 14 does not support it
//    - consteval constructors + throw give compile-time validated values (Chapter 14, Section 15)
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

int g_calls{ 0 };
int bump() { return ++g_calls; }
void boo() {}
constexpr int square(int x) { return x * x; }                 // constexpr, but NOT noexcept
constexpr int squareNoexcept(int x) noexcept { return x * x; }

static_assert(!noexcept(bump()));                              // evaluated at compile-time...
constexpr bool bumpIsNoexcept{ noexcept(bump()) };             // ...and bump() is never called
static_assert(!noexcept(boo()));                               // body is not inspected
static_assert(!noexcept(square(2)));                           // constexpr != noexcept
static_assert(noexcept(squareNoexcept(2)));

template <typename T>
void swapValues(T& a, T& b) noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T>)
{
    T tmp{ std::move(a) };
    a = std::move(b);
    b = std::move(tmp);
}

struct GoodMove { GoodMove() = default; GoodMove(GoodMove&&) noexcept {} GoodMove& operator=(GoodMove&&) noexcept { return *this; } };
struct BadMove  { BadMove() = default;  BadMove(BadMove&&) {}           BadMove& operator=(BadMove&&) { return *this; } };

static_assert(std::is_nothrow_move_constructible_v<GoodMove>, "GoodMove move constructor must be noexcept");
// static_assert(std::is_nothrow_move_constructible_v<BadMove>, "BadMove move constructor must be noexcept");   // ERROR: static assertion failed

constexpr int checkedPercent(int v)
{
    if (v < 0 || v > 100)
        throw std::out_of_range{ "percent must be in [0, 100]" };   // fine while not evaluated
    return v;
}

constexpr int withTry(int v)                                  // C++20: try/catch in constexpr
{
    try { return checkedPercent(v); }
    catch (const std::out_of_range&) { return -1; }           // reachable at RUNTIME only (until C++26)
}

struct Port
{
    int value;
    consteval Port(int p) : value{ p }
    {
        if (p < 1 || p > 65535)
            throw std::out_of_range{ "port" };                // compile error if evaluated
    }
};

int main()
{
    static_assert(checkedPercent(80) == 80);
    static_assert(withTry(50) == 50);
    // static_assert(checkedPercent(150) == 0);   // ERROR: non-constant condition (note: '<throw-expression>' is not a constant expression)
    // static_assert(withTry(150) == -1);         // ERROR until C++26: the throw is evaluated during constant evaluation
    // Port bad{ 70000 };                         // ERROR: call to consteval function is not a constant expression

    int x{ 1 };
    int y{ 2 };
    GoodMove g1{};
    GoodMove g2{};
    BadMove b1{};
    BadMove b2{};
    static_assert(noexcept(swapValues(x, y)) && noexcept(swapValues(g1, g2)));
    static_assert(!noexcept(swapValues(b1, b2)));             // conditional noexcept follows the members

    Port http{ 8080 };                                        // validated at compile-time
    std::cout << std::boolalpha << "bumpIsNoexcept = " << bumpIsNoexcept << ", g_calls = " << g_calls
              << ", withTry(150) at runtime = " << withTry(150) << ", port = " << http.value << '\n';
    return 0;
}
