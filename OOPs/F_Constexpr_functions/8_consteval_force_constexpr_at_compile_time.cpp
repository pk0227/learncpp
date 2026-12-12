// 8_consteval_force_constexpr_at_compile_time.cpp
// Demonstrates forcing a constexpr function call to evaluate at compile-time
// in a context that does NOT require a constant expression (here: std::cout <<).
//
// Problem: std::cout << compare(5, 6) does not require a constant expression, so the compiler
// may evaluate compare(5, 6) at runtime, even though both arguments are known at compile-time.
//
// Fix: pass the call through a consteval helper. The argument of a consteval function call must
// be a constant expression, so compare(5, 6) is forced to evaluate at compile-time, and the
// helper just returns the already-computed value.
//
// Both calls produce the SAME result. Only the label reveals which context ran.
// (A constexpr function should return the same value in both contexts; only side effects such
//  as logging, or a faster runtime algorithm, should differ.)
#include <iostream>
#include <string_view>
#include <type_traits>
#include <utility>

consteval auto forceCompileTime(auto value)   // abbreviated function template (C++20)
{
    return value;
}

constexpr std::pair<int, std::string_view> compare(int x, int y)
{
    const int larger{ x < y ? y : x };
    if (std::is_constant_evaluated())         // C++23 alternative: if consteval
        return { larger, "compile-time" };
    return { larger, "runtime" };
}

int main()
{
    auto [v1, how1]{ compare(5, 6) };                    // not required: compiler's choice
    std::cout << "compare(5, 6)                   = " << v1 << " (" << how1 << ")\n";

    auto [v2, how2]{ forceCompileTime(compare(5, 6)) };  // forced
    std::cout << "forceCompileTime(compare(5, 6)) = " << v2 << " (" << how2 << ")\n";

    constexpr auto res{ compare(5, 6) };                 // constexpr variable: also forced
    std::cout << "constexpr variable              = " << res.first << " (" << res.second << ")\n";

    // constexpr auto [a, b]{ compare(5, 6) };  // ERROR: structured binding declaration cannot be
    //                                          // 'constexpr' (allowed only since C++26, P2686)
    return 0;
}
