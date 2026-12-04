// 23_5_std_initializer_list/3_constexpr_initializer_list.cpp
// Demonstrates std::initializer_list in constant expressions.
//
// - std::initializer_list's size(), begin() and end() are constexpr since C++14, so a list constructor
//   can be constexpr and a class can be list-initialized at compile time.
// - Standard algorithms taking a list are constexpr too: std::max({ 4, 9, 2 }) and std::min (C++14).
// - A constexpr std::initializer_list variable at namespace scope is fine: its backing array has static
//   storage duration, so its pointers are constant expressions.
// - The list-constructor preference is resolved at compile time, so static_assert can prove it:
//       IntArray(5)  -> IntArray(int)                      (direct init ignores list constructors)
//       IntArray{ 5 } -> IntArray(std::initializer_list)    (list init prefers list constructors)
// - Constant evaluation enforces the two classic initializer_list traps:
//     * the elements are const: writing through a const_cast pointer is an error ("modifying a const
//       object ... is not allowed in a constant expression");
//     * the backing array is a temporary that dies with the full-expression. Storing the list in a
//       member and using it later is a compile error ("accessing ... outside its lifetime" on GCC 14;
//       "the value of '<anonymous>' is not usable" on g++ 11). At runtime it is silent dangling.
#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iostream>
class IntArray
{
public:
    constexpr explicit IntArray(int length) : m_length{ length }, m_fromList{ false } {}
    constexpr IntArray(std::initializer_list<int> list)   // constexpr list constructor
        : m_length{ static_cast<int>(list.size()) }, m_fromList{ true }
    {
        int i{ 0 };
        for (int value : list)                     // range-for over the list
        {
            if (i < 8)
                m_data[i] = value;
            ++i;
        }
    }
    constexpr int length() const { return m_length; }
    constexpr bool fromList() const { return m_fromList; }
    constexpr int operator[](int i) const { return m_data[i]; }
private:
    int m_data[8]{};
    int m_length{};
    bool m_fromList{};
};
static_assert(IntArray(5).length() == 5 && !IntArray(5).fromList());   // non-list constructor
static_assert(IntArray{ 5 }.length() == 1 && IntArray{ 5 }.fromList()); // list constructor wins
constexpr IntArray g_values{ 4, 8, 15, 16, 23 };
static_assert(g_values.length() == 5 && g_values[4] == 23);
constexpr std::initializer_list<int> g_list{ 1, 2, 3 };   // backing array has static storage
static_assert(g_list.size() == 3);
static_assert(*(g_list.begin() + 2) == 3);         // random-access iterator indexing
static_assert(std::max({ 4, 9, 2 }) == 9 && std::min({ 4, 9, 2 }) == 2);
constexpr int sum(std::initializer_list<int> list) // pass by value: a cheap view, like string_view
{
    int total{ 0 };
    for (int v : list)
        total += v;
    return total;
}
static_assert(sum({ 1, 2, 3, 4 }) == 10);          // the temporary list lives until the end of the call
constexpr int modifyElement()
{
    std::initializer_list<int> list{ 1, 2 };
    *const_cast<int*>(list.begin()) = 5;           // elements are const
    return *list.begin();
}
struct Holder                                      // stores a list: the backing array dangles
{
    std::initializer_list<int> list;
};
constexpr Holder makeHolder() { return Holder{ { 1, 2, 3 } }; }
// static_assert(modifyElement() == 5);            // ERROR: modifying a const object is not allowed in a constant expression
// static_assert(*makeHolder().list.begin() == 1); // ERROR: accessing the backing array outside its lifetime (dangling list)
int main()
{
    std::cout << "IntArray(5).length()  : " << IntArray(5).length() << '\n';
    std::cout << "IntArray{ 5 }.length(): " << IntArray{ 5 }.length() << '\n';
    std::cout << "sum({1,2,3,4})        : " << sum({ 1, 2, 3, 4 }) << '\n';
    std::cout << "max({4,9,2})          : " << std::max({ 4, 9, 2 }) << '\n';
    return 0;
}
