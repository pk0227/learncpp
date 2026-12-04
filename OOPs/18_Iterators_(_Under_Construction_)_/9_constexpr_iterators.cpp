// 18_Iterators_(_Under_Construction_)_/9_constexpr_iterators.cpp
// Demonstrates iterators inside constant expressions, and what constant evaluation checks for you.
//
// - Iterators are ordinary objects (or raw pointers), so iterator loops work in constexpr functions
//   (loops in constexpr: C++14). When each piece became constexpr (tested with g++ 11):
//     raw pointers, std::begin/std::end/std::cbegin on C-style arrays   : C++14
//     std::array begin/end/rbegin (iterator operations), std::size        : C++17
//     std::advance, std::next, std::prev, std::distance, reverse_iterator : C++17
//     std::ssize, iterator concepts (std::random_access_iterator, ...)    : C++20
//   Algorithms (std::sort, std::find, ...) and ranges: 10_constexpr_algorithms_and_ranges.cpp.
// - A range-based for loop is just an iterator loop (begin(), end(), !=, ++, *), so it works at
//   compile time for std::array, C-style arrays, and your own class with constexpr begin()/end().
// - Constant evaluation catches iterator undefined behavior that is silent at runtime:
//     * dereferencing end()                         -> "array subscript value '3' is outside the bounds"
//     * comparing iterators of DIFFERENT containers -> "is not a constant expression" (unspecified result)
//   GCC gap: moving a pointer more than one past the end (a + 4 on int[3]) is UB, but GCC does not
//   report it unless the pointer is dereferenced out of bounds. Clang reports it.
// - The one-past-the-end iterator itself is valid in constant expressions: you may form it and
//   compare with it, just not dereference it.
// - Iterator invalidation (std::vector) at compile time: 11_iterator_invalidation_at_compile_time.cpp.
#include <array>
#include <iostream>
#include <iterator>
#include <type_traits>
#include <vector>
#if defined(__cpp_lib_concepts)
#include <concepts>
#endif
constexpr int sumWithPointers()
{
    int arr[]{ 1, 2, 3, 4 };
    int sum{ 0 };
    for (const int* p{ arr }; p != arr + 4; ++p)   // pointer as an iterator, end = one past the last
        sum += *p;
    return sum;
}
static_assert(sumWithPointers() == 10);
constexpr int sumWithStdBegin()
{
    int arr[]{ 5, 6, 7 };
    int sum{ 0 };
    for (auto it{ std::cbegin(arr) }; it != std::cend(arr); ++it)   // non-member functions, C-style array
        sum += *it;
    return sum + static_cast<int>(std::size(arr)); // 18 + 3
}
static_assert(sumWithStdBegin() == 21);
constexpr int reverseDigits()
{
    std::array arr{ 1, 2, 3 };
    int result{ 0 };
    for (auto it{ arr.rbegin() }; it != arr.rend(); ++it)   // reverse_iterator: ++ moves backward
        result = result * 10 + *it;
    return result;
}
static_assert(reverseDigits() == 321);
constexpr int navigation()
{
    std::array arr{ 10, 20, 30, 40 };
    auto it{ arr.begin() };
    std::advance(it, 2);                           // it -> 30
    int value{ *it + *std::next(arr.begin()) + *std::prev(arr.end()) };   // 30 + 20 + 40
    return value + static_cast<int>(std::distance(arr.begin(), arr.end())); // + 4
}
static_assert(navigation() == 94);
constexpr int writeThroughIterators()
{
    std::array<int, 4> arr{};
    int next{ 1 };
    for (auto& element : arr)                      // range-for by reference: writes the elements
    {
        element = next * (next + 1);               // 1*2, 2*3, 3*4, 4*5
        ++next;
    }
    return arr[3];
}
static_assert(writeThroughIterators() == 20);
class IntRange                                     // a custom range with its own iterator, all constexpr
{
public:
    class Iterator
    {
    public:
        constexpr explicit Iterator(int value) : m_value{ value } {}
        constexpr int operator*() const { return m_value; }
        constexpr Iterator& operator++() { ++m_value; return *this; }
        constexpr bool operator!=(const Iterator& other) const { return m_value != other.m_value; }
    private:
        int m_value{};
    };
    constexpr IntRange(int first, int last) : m_first{ first }, m_last{ last } {}
    constexpr Iterator begin() const { return Iterator{ m_first }; }
    constexpr Iterator end() const { return Iterator{ m_last }; }
private:
    int m_first{};
    int m_last{};
};
constexpr int sumRange(int first, int last)
{
    int sum{ 0 };
    for (int x : IntRange{ first, last })          // range-for over our own type at compile time
        sum += x;
    return sum;
}
static_assert(sumRange(1, 5) == 10);               // 1 + 2 + 3 + 4 (end is exclusive)
constexpr std::array g_squares{ 1, 4, 9, 16 };
constexpr const int* g_last{ g_squares.data() + 3 };
static_assert(*g_last == 16);
static_assert(g_squares.end() - g_squares.begin() == 4);   // forming/comparing end() is fine
#if defined(__cpp_lib_concepts)
static_assert(std::contiguous_iterator<int*>);     // C++20 iterator concepts, checked at compile time
static_assert(std::contiguous_iterator<std::array<int, 3>::iterator>);
static_assert(std::random_access_iterator<std::vector<int>::iterator>);
static_assert(!std::contiguous_iterator<std::array<int, 3>::reverse_iterator>);   // reverse is random access only
#endif
static_assert(std::is_same_v<std::iterator_traits<int*>::iterator_category, std::random_access_iterator_tag>);
constexpr int derefEnd()
{
    std::array arr{ 1, 2, 3 };
    return *arr.end();                             // end() is one PAST the last element
}
constexpr bool compareDifferentContainers()
{
    std::array a{ 1 };
    std::array b{ 2 };
    return a.begin() < b.begin();                  // unrelated objects: unspecified order
}
// static_assert(derefEnd() == 0);                 // ERROR: array subscript value '3' is outside the bounds (dereferencing end())
// static_assert(compareDifferentContainers());    // ERROR: comparing iterators of different arrays is not a constant expression
int main()
{
    constexpr int a{ sumWithPointers() };          // all computed by the compiler
    constexpr int b{ reverseDigits() };
    constexpr int c{ navigation() };
    constexpr int d{ sumRange(1, 5) };
    std::cout << "pointer loop      : " << a << '\n';
    std::cout << "reverse iterators : " << b << '\n';
    std::cout << "advance/next/prev : " << c << '\n';
    std::cout << "custom range      : " << d << '\n';
    std::cout << "runtime loop      : ";
    for (auto it{ g_squares.cbegin() }; it != g_squares.cend(); ++it)   // same iterators at runtime
        std::cout << *it << ' ';
    std::cout << '\n';
    return 0;
}
