// 20_3_Recursion/4_constexpr_recursion_and_limits.cpp
// Demonstrates recursion in constant expressions, and the compiler limits that replace stack overflow.
//
// - Recursion has been allowed in constexpr functions since C++11 (C++11 constexpr functions were a
//   single return statement, so recursion was THE way to loop). Since C++14 loops are allowed too.
// - Constant evaluation does not run on the program's call stack, so there is no stack overflow at
//   compile time. Instead the compiler enforces limits and reports a compile error:
//     * recursion depth : GCC -fconstexpr-depth (default 512): "constexpr evaluation depth exceeds
//                         maximum of 512". A missing termination condition hits this limit.
//     * total work      : GCC -fconstexpr-ops-limit (default 33554432 = 2^25 operations): "constexpr
//                         evaluation operation count exceeds limit". Naive recursive fibonacci(80) hits it.
//   (Clang: -fconstexpr-depth, default 512, and -fconstexpr-steps.) The limits are per evaluation.
// - So the runtime advice applies even more at compile time: prefer iteration or memoization for
//   deep or exponential recursion.
// - Memoization: a function-local static cache cannot be used at compile time.
//     C++20 and earlier: even DECLARING "static int cache[10];" in a constexpr function is an error
//       ("'cache' declared 'static' in 'constexpr' function").
//     C++23 (P2242): the declaration is allowed, but evaluating it in a constant expression fails.
//     C++23 (P2647): "static constexpr" locals (read-only tables) are usable at compile time.
//   Use a local std::array as the cache instead (it lives only for that evaluation).
// - GCC note (observed on g++ 11 and GCC 14): GCC caches results of constexpr calls it already evaluated, so
//   depth(600) can pass after depth(500) was evaluated, because only 100 new levels are needed.
//   Don't rely on that; countDown() below is a fresh function to show the real limit.
// - Tail-call optimization is a runtime code generation detail; it does not change the constexpr depth limit.
#include <array>
#include <iostream>
constexpr long long fibonacciRecursive(int n)      // exponential: fine for small n only
{
    return n < 2 ? n : fibonacciRecursive(n - 1) + fibonacciRecursive(n - 2);
}
static_assert(fibonacciRecursive(20) == 6765);
constexpr long long fibonacciMemo(int n)           // memoization with a local array (O(n))
{
    std::array<long long, 93> cache{};             // fib(92) is the largest that fits in long long
    cache[1] = 1;
    for (int i{ 2 }; i <= n; ++i)
        cache[static_cast<std::size_t>(i)] = cache[static_cast<std::size_t>(i - 1)] + cache[static_cast<std::size_t>(i - 2)];
    return cache[static_cast<std::size_t>(n)];
}
static_assert(fibonacciMemo(90) == 2880067194370816120LL);
constexpr long long fibonacciIterative(int n)      // iterative: O(n) time, O(1) space
{
    long long previous{ 0 };
    long long current{ 1 };
    for (int i{ 0 }; i < n; ++i)
    {
        long long next{ previous + current };
        previous = current;
        current = next;
    }
    return previous;
}
static_assert(fibonacciIterative(90) == fibonacciMemo(90));
constexpr int sumDigits(int n) { return n < 10 ? n : n % 10 + sumDigits(n / 10); }   // shallow recursion
static_assert(sumDigits(98765) == 35);
constexpr bool isOdd(int n);                       // mutual recursion works too
constexpr bool isEven(int n) { return n == 0 ? true : isOdd(n - 1); }
constexpr bool isOdd(int n) { return n == 0 ? false : isEven(n - 1); }
static_assert(isEven(100) && isOdd(7));
constexpr int depth(int n) { return n == 0 ? 0 : 1 + depth(n - 1); }
static_assert(depth(500) == 500);                  // under the default depth limit of 512
#if defined(__cpp_constexpr) && __cpp_constexpr >= 202211L
constexpr int lookupSquare(int i)                  // C++23: static constexpr local (read-only table)
{
    static constexpr int table[]{ 0, 1, 4, 9, 16 };
    return table[i];
}
static_assert(lookupSquare(3) == 9);
#endif
constexpr int noTermination(int n) { return noTermination(n + 1); }   // missing base case
constexpr int countDown(int n) { return n == 0 ? 0 : 1 + countDown(n - 1); }
// static_assert(noTermination(0) == 0);           // ERROR: constexpr evaluation depth exceeds maximum of 512
// static_assert(countDown(600) == 600);           // ERROR: depth 600 exceeds the default limit (raise with -fconstexpr-depth=1000)
// static_assert(fibonacciRecursive(80) > 0);      // ERROR: constexpr evaluation operation count exceeds limit (exponential recursion)
// constexpr int staticCache(int n) { static int cache[10]{}; return cache[n] = n * n; } static_assert(staticCache(3) == 9);   // ERROR: mutable static local in a constexpr function
int main()
{
    constexpr long long memo{ fibonacciMemo(90) }; // computed by the compiler
    std::cout << "fibonacciRecursive(20) : " << fibonacciRecursive(20) << '\n';
    std::cout << "fibonacciMemo(90)      : " << memo << '\n';
    std::cout << "fibonacciIterative(90) : " << fibonacciIterative(90) << '\n';
    std::cout << "sumDigits(98765)       : " << sumDigits(98765) << '\n';
    return 0;
}
