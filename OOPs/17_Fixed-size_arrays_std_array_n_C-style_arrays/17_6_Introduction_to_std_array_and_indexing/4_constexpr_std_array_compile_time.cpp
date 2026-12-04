// 17_6_Introduction_to_std_array_and_indexing/4_constexpr_std_array_compile_time.cpp
// Demonstrates std::array as THE compile-time container, standard by standard.
// Compile with -std=c++20 or later (std::sort and std::to_array need C++20).
//
// - C++11: a constexpr std::array can be created and read (size(), const operator[]).
// - C++17: the NON-const member functions (operator[], at(), begin(), ...) are constexpr too, so a
//   std::array can be filled and modified inside a constexpr function and then returned.
// - C++20: most <algorithm> and <numeric> functions are constexpr (std::sort, std::fill,
//   std::accumulate, ...), and std::array::fill/swap are constexpr. A table can be sorted at
//   compile-time.
// - std::get<I>(arr) checks the index at compile-time (template argument).
// - Length through a reference parameter: std::size(arr) / arr.size() on a const std::array&
//   parameter was not a constant expression before P2280 (a C++23 change). GCC 14 accepts it in
//   ALL language modes (applied as a defect fix); g++ 11 rejects it. The portable workaround is a
//   template parameter N.
// - std::to_array<short>({ 9, 7, 5 }): useful because there is NO literal suffix for short, so
//   CTAD (std::array{ 9, 7, 5 }) would deduce int. short IS a literal type.
#include <algorithm>
#include <array>
#include <iostream>
#include <numeric>
#include <type_traits>

constexpr std::array<int, 5> squares()      // C++17: modify a std::array inside a constexpr function
{
    std::array<int, 5> result{};
    for (std::size_t i{ 0 }; i < result.size(); ++i)
        result[i] = static_cast<int>(i * i);
    return result;
}

constexpr std::array<int, 6> sortedAtCompileTime()   // C++20: constexpr std::sort
{
    std::array<int, 6> a{ 9, 2, 7, 1, 8, 3 };
    std::sort(a.begin(), a.end());
    return a;
}

template <typename T, std::size_t N>
constexpr std::size_t lengthOf(const std::array<T, N>&) { return N; }   // portable: N is a template parameter

#if defined(__GNUC__) && __GNUC__ >= 14
void viaReference(const std::array<int, 3>& arr)
{
    static_assert(std::size(arr) == 3);       // P2280: OK on GCC 14, error on g++ 11
}
#endif

int main()
{
    constexpr auto sq{ squares() };
    static_assert(sq[4] == 16);

    constexpr auto sorted{ sortedAtCompileTime() };
    static_assert(sorted.front() == 1 && sorted.back() == 9);
    static_assert(std::accumulate(sorted.begin(), sorted.end(), 0) == 30);   // C++20 constexpr <numeric>

    static_assert(std::get<2>(sorted) == 3);   // compile-time bounds-checked access
    // static_assert(std::get<6>(sorted) == 0);   // ERROR: static assertion failed: array index is within bounds

    constexpr auto shorts{ std::to_array<short>({ 9, 7, 5 }) };
    static_assert(std::is_same_v<decltype(shorts), const std::array<short, 3>>);
    constexpr std::array ints{ 9, 7, 5 };     // CTAD: deduces int (no short literal exists)
    static_assert(std::is_same_v<decltype(ints), const std::array<int, 3>>);

    std::array<int, 3> runtimeArr{ 1, 2, 3 };
    static_assert(lengthOf(runtimeArr) == 3); // works everywhere: N comes from the type

    for (int x : sorted)
        std::cout << x << ' ';
    std::cout << "| sq[3] = " << sq[3] << '\n';
    return 0;
}
