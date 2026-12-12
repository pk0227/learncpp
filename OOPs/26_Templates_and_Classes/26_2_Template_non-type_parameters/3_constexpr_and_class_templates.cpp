// 26_2_Template_non-type_parameters/3_constexpr_and_class_templates.cpp
// Demonstrates compile-time features of class templates.
//
// 1. Non-type template ARGUMENTS must be constant expressions, and no narrowing is applied:
//        StaticArray<int, n>    with a runtime n   -> "the value of 'n' is not usable in a constant expression"
//        Small<int, 300>        for an unsigned char parameter -> "narrowing conversion of '300'"
//    (Full argument rules: Chapter 11, Section 11.6.)
// 2. Inside the template, a non-type PARAMETER is a constant: it can size arrays, appear in
//    static_assert, and initialize static constexpr members.
// 3. C++17: "auto" non-type parameters in class templates (the type is deduced from the argument).
//    C++20: structural class types as non-type parameters (Chapter 11, 8_class_type_nttp_and_fixed_string.cpp).
// 4. Member functions of class templates can be constexpr, and a constexpr object of a class
//    template works like any other literal type (Chapter 14, Section 15). Before C++23, a constexpr
//    member function that cannot be constexpr for some T is silently non-constexpr for that T.
// 5. C++17 CTAD can use DEFAULT template arguments: "FixedBuffer b;" deduces FixedBuffer<int, 10>.
//    Before C++17 the empty brackets were required: "FixedBuffer<> b;".
#include <iostream>

template <typename T, int Size>
class StaticArray
{
    static_assert(Size > 0, "StaticArray: Size must be positive");   // checked per instantiation
    T m_data[Size]{};

public:
    static constexpr int capacity{ Size };                          // parameter used as a constant
    constexpr T& operator[](int i) { return m_data[i]; }
    constexpr const T& operator[](int i) const { return m_data[i]; }
    constexpr int size() const { return Size; }
};

template <typename T, unsigned char N>
struct Small { T data[N]{}; };

template <typename T, auto N>                                       // C++17 auto non-type parameter
struct Buffer { T data[N]{}; static constexpr auto count{ N }; };

struct Dims { int rows; int cols; };                                // structural: public members
template <Dims D>                                                   // C++20 class-type parameter
struct Grid
{
    int cells[D.rows * D.cols]{};
    static constexpr int area{ D.rows * D.cols };
};

template <typename T = int, int Size = 10>
class FixedBuffer
{
    T m_data[Size]{};
public:
    constexpr int size() const { return Size; }
};

constexpr int fillAndSum()
{
    StaticArray<int, 4> arr{};                 // a class template used inside constant evaluation
    for (int i{ 0 }; i < arr.size(); ++i)
        arr[i] = i * i;
    return arr[0] + arr[1] + arr[2] + arr[3];  // 0 + 1 + 4 + 9
}

int main()
{
    static_assert(StaticArray<double, 8>::capacity == 8);
    static_assert(fillAndSum() == 14);
    static_assert(Buffer<char, 3u>::count == 3u);
    static_assert(Grid<Dims{ 2, 3 }>::area == 6);
    static_assert(sizeof(Grid<Dims{ 2, 3 }>) == 6 * sizeof(int));

    FixedBuffer b{};                           // C++17 CTAD with the default arguments: FixedBuffer<int, 10>
    static_assert(FixedBuffer<>{}.size() == 10);

    // StaticArray<int, 0> empty;              // ERROR: static assertion failed: StaticArray: Size must be positive
    // int n{ 3 };
    // StaticArray<int, n> runtimeSized;       // ERROR: the value of 'n' is not usable in a constant expression
    // Small<int, 300> tooBig;                 // ERROR: narrowing conversion of '300' from 'int' to 'unsigned char'

    std::cout << fillAndSum() << ' ' << b.size() << ' ' << Grid<Dims{ 4, 5 }>::area << '\n';
    return 0;
}
