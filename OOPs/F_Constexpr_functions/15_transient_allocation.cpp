// 15_transient_allocation.cpp
// Demonstrates dynamic memory allocation during constant evaluation (C++20).
//
// - new / delete (and std::allocator) may be used inside a constant evaluation.
// - Every allocation must be freed before THAT evaluation ends ("transient" allocation).
// - Memory still allocated when the evaluation ends ("non-transient" allocation) is an error:
//   a pointer into compile-time heap memory cannot survive into the running program.
// - This is what makes std::vector and std::string usable inside constexpr functions (C++20),
//   e.g. build a std::vector, compute something from it, and return the result.
//   That needs library support: GCC 12+ / libstdc++. g++ 11 only supports the raw new/delete below.
// - Common pattern: compute the data with a temporary std::vector, then copy it into a
//   std::array (which has no heap memory) to keep it as a constexpr variable.
#include <iostream>

constexpr int sumOfSquares(int n)
{
    int* data{ new int[n] };        // compile-time heap allocation
    for (int i{ 0 }; i < n; ++i)
        data[i] = (i + 1) * (i + 1);
    int sum{ 0 };
    for (int i{ 0 }; i < n; ++i)
        sum += data[i];
    delete[] data;                  // freed before the evaluation ends: transient -> OK
    return sum;
}

constexpr int leaks()
{
    int* p{ new int{ 5 } };
    return *p;                      // never deleted
}

// std::vector inside constexpr functions: compiled only where the library supports it (GCC 12+),
// selected with the __cpp_lib_constexpr_vector feature-test macro.
#include <array>
#include <vector>
#if defined(__cpp_lib_constexpr_vector) && __cpp_lib_constexpr_vector >= 201907L
#define HAS_CONSTEXPR_VECTOR 1
constexpr int vectorSum()
{
    std::vector<int> v{ 1, 2, 3 };
    v.push_back(4);                 // grows on the compile-time heap
    int s{ 0 };
    for (int x : v)
        s += x;
    return s;                       // v is destroyed here: its memory is freed in this evaluation
}

// Pattern: build with a vector, keep the result in a std::array (no heap memory)
constexpr std::array<int, 3> firstSquares()
{
    std::vector<int> v{};
    for (int i{ 1 }; i <= 3; ++i)
        v.push_back(i * i);
    std::array<int, 3> result{};
    for (std::size_t i{ 0 }; i < result.size(); ++i)
        result[i] = v[i];
    return result;
}
constexpr auto squares{ firstSquares() };
// constexpr std::vector<int> kept{ 1, 2, 3 };   // ERROR everywhere: non-transient allocation
#else
#define HAS_CONSTEXPR_VECTOR 0
#endif

int main()
{
    static_assert(sumOfSquares(3) == 14);           // 1 + 4 + 9
    std::cout << sumOfSquares(4) << '\n';           // 30 (runtime call works too)
#if HAS_CONSTEXPR_VECTOR
    static_assert(vectorSum() == 10);
    static_assert(squares[2] == 9);
    std::cout << "constexpr std::vector checks passed, squares[2] = " << squares[2] << '\n';
#else
    std::cout << "constexpr std::vector checks skipped (library lacks constexpr vector)\n";
#endif

    // constexpr int bad{ leaks() };                // ERROR: allocated storage has not been deallocated
    // constexpr int* p{ new int{ 1 } };            // ERROR: non-transient allocation
    std::cout << leaks() << '\n';                   // runtime call: just a normal memory leak
    return 0;
}
