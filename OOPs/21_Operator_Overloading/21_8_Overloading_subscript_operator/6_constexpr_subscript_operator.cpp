// 21_8_Overloading_subscript_operator/6_constexpr_subscript_operator.cpp
// Demonstrates constexpr operator[] and the C++23 subscript features.
//
// - The const and non-const operator[] pair (Section 9) can both be constexpr. The non-const one
//   can write elements of objects created during constant evaluation.
// - An out-of-range index inside a constant evaluation is undefined behavior, which the compiler
//   must reject: a bad constant index becomes a compile error instead of silent corruption. A
//   checked at() that throws gives the same compile error, plus an exception at runtime.
// - C++23 additions (GCC 12-13+; guarded with feature-test macros so g++ 11 still compiles):
//   - multidimensional subscript: operator[](row, col)          (__cpp_multidimensional_subscript)
//   - static operator[] for types with no state                 (__cpp_static_call_operator)
//   - "deducing this": ONE operator[] replaces the const/non-const pair (__cpp_explicit_this_parameter)
#include <array>
#include <cstddef>
#include <iostream>
#include <stdexcept>

class IntList
{
    std::array<int, 4> m_data{};

public:
    constexpr int& operator[](std::size_t i) { return m_data[i]; }               // non-const
    constexpr const int& operator[](std::size_t i) const { return m_data[i]; }   // const
    constexpr const int& at(std::size_t i) const
    {
        if (i >= m_data.size())
            throw std::out_of_range{ "IntList::at" };
        return m_data[i];
    }
};

constexpr IntList makeList()
{
    IntList list{};
    for (std::size_t i{ 0 }; i < 4; ++i)
        list[i] = static_cast<int>(i * 10);      // non-const operator[] at compile-time
    return list;
}

constexpr IntList g_list{ makeList() };

#if defined(__cpp_multidimensional_subscript) && __cpp_multidimensional_subscript >= 202110L
struct Matrix2x2
{
    int cells[4]{};
    constexpr int& operator[](int row, int col) { return cells[row * 2 + col]; }
};
constexpr int matrixDemo() { Matrix2x2 m{}; m[1, 0] = 7; return m[1, 0]; }
static_assert(matrixDemo() == 7);
#endif

#if defined(__cpp_static_call_operator) && __cpp_static_call_operator >= 202207L
struct Squares
{
    static constexpr int operator[](int i) { return i * i; }   // no object state needed
};
static_assert(Squares{}[5] == 25);
#endif

#if defined(__cpp_explicit_this_parameter) && __cpp_explicit_this_parameter >= 202110L
struct Buffer
{
    std::array<int, 3> data{};
    constexpr auto& operator[](this auto& self, std::size_t i) { return self.data[i]; }   // one function, both constnesses
};
constexpr int bufferDemo() { Buffer b{}; b[2] = 4; const Buffer& view{ b }; return view[2]; }
static_assert(bufferDemo() == 4);
#endif

int main()
{
    static_assert(g_list[3] == 30);              // const operator[] on a constexpr object
    static_assert(g_list.at(1) == 10);
    // static_assert(g_list[4] == 0);            // ERROR: non-constant condition (index 4 is out of bounds)
    // static_assert(g_list.at(4) == 0);         // ERROR: non-constant condition ('<throw-expression>' evaluated)

    try
    {
        std::cout << g_list.at(9) << '\n';       // runtime: throws
    }
    catch (const std::out_of_range& e)
    {
        std::cout << "runtime: " << e.what() << '\n';
    }
#if defined(__cpp_multidimensional_subscript) && __cpp_multidimensional_subscript >= 202110L
    std::cout << "C++23 multidimensional operator[]: " << matrixDemo() << '\n';
#endif
    std::cout << g_list[2] << '\n';
    return 0;
}
