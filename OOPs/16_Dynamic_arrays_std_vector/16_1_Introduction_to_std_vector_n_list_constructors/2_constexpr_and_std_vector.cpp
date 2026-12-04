// 16_1_Introduction_to_std_vector_n_list_constructors/2_constexpr_and_std_vector.cpp
// Demonstrates exactly what std::vector can and cannot do with constexpr.
//
// - C++20 made almost every std::vector member function constexpr (constructors, push_back,
//   size(), operator[], the destructor, ...). So a std::vector can be created, grown, used and
//   destroyed INSIDE a constant evaluation (library support: GCC 12+ / libstdc++).
// - A constexpr std::vector VARIABLE is still impossible: its elements live in heap memory, and
//   memory allocated during constant evaluation must be freed before the evaluation ends
//   ("transient allocation", F_Constexpr_functions Section 8). Use std::array for constexpr arrays.
// - size() being constexpr does NOT make the size of an ordinary vector a compile-time value: the
//   vector object itself is created at runtime. That is why you can only assert(v.size() >= n),
//   not static_assert, on a std::vector parameter (even with C++23 P2280, because size() has to
//   read the vector's data members). std::array is different: its size is part of its TYPE.
// - Pattern: compute with a temporary vector inside a constexpr function, copy the result into a
//   std::array, and keep the std::array as the constexpr variable.
// On g++ 11 the C++20 parts are skipped (selected with the __cpp_lib_constexpr_vector macro).
#include <array>
#include <cassert>
#include <iostream>
#include <tuple>      // std::tuple_size_v
#include <vector>

#if defined(__cpp_lib_constexpr_vector) && __cpp_lib_constexpr_vector >= 201907L
constexpr int sumWithVector(int n)
{
    std::vector<int> v{};
    for (int i{ 1 }; i <= n; ++i)
        v.push_back(i);              // grows on the compile-time heap
    int sum{ 0 };
    for (int x : v)
        sum += x;
    return sum;                      // v is destroyed here, freeing its memory
}

constexpr std::array<int, 4> evens()
{
    std::vector<int> tmp{};
    for (int i{ 0 }; tmp.size() < 4; ++i)
        if (i % 2 == 0)
            tmp.push_back(i);
    std::array<int, 4> result{};
    for (std::size_t i{ 0 }; i < result.size(); ++i)
        result[i] = tmp[i];
    return result;                   // std::array owns no heap memory: can be kept
}

constexpr auto g_evens{ evens() };
// constexpr std::vector<int> g_bad{ 1, 2, 3 };   // ERROR: allocated memory would survive the evaluation
#endif

void needsFour(const std::vector<int>& v)
{
    assert(v.size() >= 4 && "needsFour: vector too short");   // runtime check only
    // static_assert(v.size() >= 4);              // ERROR: non-constant condition for static assertion
    std::cout << "needsFour got " << v.size() << " elements\n";
}

void needsFourArray(const std::array<int, 4>& a)
{
    static_assert(std::tuple_size_v<std::array<int, 4>> >= 4);   // the size is in the TYPE
    std::cout << "needsFourArray got " << a.size() << " elements\n";
}

int main()
{
#if defined(__cpp_lib_constexpr_vector) && __cpp_lib_constexpr_vector >= 201907L
    static_assert(sumWithVector(4) == 10);
    static_assert(g_evens[3] == 6);
    std::cout << "constexpr vector used inside constant evaluation: " << sumWithVector(4)
              << ", g_evens[3] = " << g_evens[3] << '\n';
#else
    std::cout << "constexpr std::vector parts skipped (library lacks C++20 constexpr vector)\n";
#endif
    needsFour({ 1, 2, 3, 4 });
    needsFourArray({ 1, 2, 3, 4 });
    return 0;
}
