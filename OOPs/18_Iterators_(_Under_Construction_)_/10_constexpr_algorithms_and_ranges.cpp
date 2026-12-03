// 18_Iterators_(_Under_Construction_)_/10_constexpr_algorithms_and_ranges.cpp
// Demonstrates standard algorithms and C++20 ranges running at compile time on iterators.
//
// - C++20 (P0202, P0879, P1645) made almost all of <algorithm> and <numeric> constexpr: std::sort,
//   std::find, std::count_if, std::reverse, std::copy, std::fill, std::accumulate, std::iota, ...
//   (C++17 and earlier: not constexpr, tested with g++ 11.)
//   Not constexpr: parallel versions (execution policies) and algorithms that may allocate a temporary
//   buffer (std::stable_sort, std::inplace_merge, std::stable_partition) until C++26 (P2562; GCC 14
//   does not have it yet, "call to non-constexpr function std::stable_sort").
// - C++20 ranges algorithms (std::ranges::sort, std::ranges::find, ...) and views (filter, transform,
//   take, reverse, iota) are constexpr too, so a lazy pipeline can run inside static_assert.
// - Typical use: build a lookup table at compile time with an algorithm, then use it at runtime for free.
// - Dangling protection is checked at compile time: std::ranges::find on a TEMPORARY container returns
//   std::ranges::dangling instead of an iterator, so using the result does not compile.
// - Containers: std::array works since C++17; std::vector/std::string only inside constexpr functions
//   since C++20 (Chapter 16), and they need GCC 12+ (g++ 11 lacks constexpr std::vector).
#include <algorithm>
#include <array>
#include <iostream>
#include <numeric>
#include <ranges>
#include <type_traits>
#include <vector>
constexpr std::array<int, 5> sortedCopy(std::array<int, 5> arr)
{
    std::sort(arr.begin(), arr.end());             // constexpr std::sort (C++20)
    return arr;
}
constexpr std::array g_sorted{ sortedCopy({ 5, 3, 1, 4, 2 }) };
static_assert(g_sorted == std::array{ 1, 2, 3, 4, 5 });   // std::array operator== is constexpr
constexpr bool classicAlgorithms()
{
    std::array<int, 6> arr{};
    std::iota(arr.begin(), arr.end(), 1);          // 1 2 3 4 5 6
    std::reverse(arr.begin(), arr.end());          // 6 5 4 3 2 1
    auto it{ std::find(arr.begin(), arr.end(), 4) };
    auto evens{ std::count_if(arr.begin(), arr.end(), [](int x) { return x % 2 == 0; }) };   // constexpr lambda
    int total{ std::accumulate(arr.begin(), arr.end(), 0) };
    std::array<int, 6> copy{};
    std::copy(arr.begin(), arr.end(), copy.begin());
    return (it - arr.begin()) == 2 && evens == 3 && total == 21 && copy[0] == 6
        && std::is_sorted(g_sorted.begin(), g_sorted.end())
        && std::binary_search(g_sorted.begin(), g_sorted.end(), 3);
}
static_assert(classicAlgorithms());
constexpr std::array<int, 10> makeSquareTable()   // compile-time lookup table
{
    std::array<int, 10> table{};
    std::iota(table.begin(), table.end(), 0);
    std::transform(table.begin(), table.end(), table.begin(), [](int x) { return x * x; });
    return table;
}
constexpr auto g_squareTable{ makeSquareTable() };
static_assert(g_squareTable[9] == 81);
constexpr int rangesPipeline()
{
    std::array arr{ 1, 2, 3, 4, 5, 6, 7, 8 };
    int sum{ 0 };
    for (int x : arr | std::views::filter([](int v) { return v % 2 == 0; })   // 2 4 6 8
                     | std::views::transform([](int v) { return v * v; })     // 4 16 36 64
                     | std::views::take(3))                                   // 4 16 36
        sum += x;
    return sum;
}
static_assert(rangesPipeline() == 56);
constexpr bool rangesAlgorithms()
{
    std::array arr{ 3, 1, 2 };
    std::ranges::sort(arr);                        // pass the whole range, no begin/end pair
    auto it{ std::ranges::find(arr, 2) };
    int fromIota{ 0 };
    for (int x : std::views::iota(1, 4) | std::views::reverse)   // 3 2 1
        fromIota = fromIota * 10 + x;
    return arr == std::array{ 1, 2, 3 } && *it == 2 && fromIota == 321;
}
static_assert(rangesAlgorithms());
// Dangling protection: the temporary vector dies at the end of the full expression.
static_assert(std::is_same_v<decltype(std::ranges::find(std::vector<int>{ 1, 2 }, 1)), std::ranges::dangling>);
static_assert(!std::is_same_v<decltype(std::ranges::find(g_sorted, 1)), std::ranges::dangling>);   // lvalue: real iterator
#if defined(__cpp_lib_constexpr_vector) && __cpp_lib_constexpr_vector >= 201907L
constexpr int vectorAlgorithms()                   // C++20 constexpr std::vector (GCC 12+)
{
    std::vector<int> v{ 4, 1, 3 };
    v.push_back(2);
    std::ranges::sort(v);
    return v.front() * 1000 + v.back() * 100 + static_cast<int>(v.size());
}
static_assert(vectorAlgorithms() == 1404);
#endif
// static_assert(*std::ranges::find(std::vector<int>{ 1, 2 }, 1) == 1);   // ERROR: std::ranges::dangling cannot be dereferenced
int main()
{
    std::cout << "sorted at compile time : ";
    for (int x : g_sorted)
        std::cout << x << ' ';
    std::cout << "\nsquare table (runtime) : " << g_squareTable[7] << '\n';
    constexpr int pipeline{ rangesPipeline() };    // computed by the compiler
    std::cout << "ranges pipeline        : " << pipeline << '\n';
#if defined(__cpp_lib_constexpr_vector) && __cpp_lib_constexpr_vector >= 201907L
    std::cout << "constexpr vector algos : " << vectorAlgorithms() << '\n';
#else
    std::cout << "constexpr std::vector needs GCC 12+ (__cpp_lib_constexpr_vector)\n";
#endif
    return 0;
}
