// 16_constexpr_limits_and_lookup_tables.cpp
// Demonstrates compiler limits on constant evaluation, and building a lookup table at compile-time.
//
// Compilers cap constant evaluation so that a bad constexpr call cannot hang the build.
// Defaults on GCC (g++ 11):
//   -fconstexpr-depth=512          maximum recursion depth
//   -fconstexpr-loop-limit=262144  maximum iterations of a single loop
//   -fconstexpr-ops-limit=33554432 maximum number of operations in one evaluation
// Clang uses -fconstexpr-depth and -fconstexpr-steps; MSVC uses /constexpr:depth and /constexpr:steps.
// Hitting a limit is a compile error, not UB. Raise the limit or reduce the work.
//
// Compile-time work also costs build time. Moving a 1-second computation into constexpr moves
// that second into EVERY build of every file that triggers it.
#include <array>
#include <cstddef>
#include <iostream>

constexpr unsigned long long factorialRec(int n) { return n <= 1 ? 1 : n * factorialRec(n - 1); }

constexpr long long sumTo(long long n)
{
    long long s{ 0 };
    for (long long i{ 1 }; i <= n; ++i)
        s += i;
    return s;
}

// Build a table at compile-time: the program contains only the finished data
template <std::size_t N>
constexpr std::array<unsigned long long, N> makeFactorialTable()
{
    std::array<unsigned long long, N> table{};
    table[0] = 1;
    for (std::size_t i{ 1 }; i < N; ++i)
        table[i] = table[i - 1] * i;
    return table;
}

constexpr auto factorials{ makeFactorialTable<21>() };   // 20! is the largest that fits in 64 bits

int main()
{
    static_assert(factorialRec(20) == 2'432'902'008'176'640'000ULL);
    static_assert(sumTo(1000) == 500'500);
    static_assert(factorials[10] == 3'628'800);

    // constexpr auto deep{ factorialRec(600) };   // ERROR: evaluation depth exceeds maximum of 512
    // constexpr auto big{ sumTo(1'000'000) };     // ERROR: loop iteration count exceeds limit of 262144

    int n{ 15 };
    std::cout << n << "! = " << factorials[static_cast<std::size_t>(n)] << '\n';   // runtime lookup
    return 0;
}
