// 11_6_Non-type_template_parameters/8_class_type_nttp_and_fixed_string.cpp
// Demonstrates class-type non-type template parameters (C++20).
//
// A class type can be a non-type template parameter if it is STRUCTURAL:
//   - it is a literal type (constexpr constructor or aggregate, constexpr destructor; Chapter 14 §15)
//   - ALL base classes and non-static data members are PUBLIC and NOT mutable
//   - the types of those members are themselves structural (or arrays of them)
// Two template arguments are the same if all their members are equal, member by member.
// A private member or a mutable member makes the class non-structural:
//   "'P' is not a valid type for a template non-type parameter because it is not structural"
//
// Main practical use: passing STRINGS as template arguments. A string literal cannot be a template
// argument directly, but a small structural class can be constructed from one (FixedString below).
// The template parameter list then deduces the length through CTAD. Libraries use this for
// compile-time format strings, named fields, units, etc.
#include <algorithm>
#include <cstddef>
#include <iostream>

struct Point                       // structural: public, non-mutable members
{
    int x{};
    int y{};
};

template <Point P>
constexpr int manhattan() { return (P.x < 0 ? -P.x : P.x) + (P.y < 0 ? -P.y : P.y); }

class Hidden                       // NOT structural: private member
{
    int m_v{};
public:
    constexpr Hidden(int v) : m_v{ v } {}
};
// template <Hidden H> void useHidden() {}   // ERROR: 'Hidden' is not a valid type for a template non-type parameter because it is not structural

template <std::size_t N>
struct FixedString
{
    char data[N]{};                                    // public member: structural
    constexpr FixedString(const char (&text)[N]) { std::copy_n(text, N, data); }
    constexpr std::size_t length() const { return N - 1; }   // without the '\0'
};

template <FixedString Name>        // CTAD deduces N from the literal
void greet()
{
    static_assert(Name.length() > 0, "name must not be empty");
    std::cout << "Hello, " << Name.data << " (" << Name.length() << " chars)\n";
}

int main()
{
    static_assert(manhattan<Point{ 3, -4 }>() == 7);
    std::cout << manhattan<Point{ 1, 2 }>() << '\n';

    greet<"world">();              // a string as a template argument (C++20)
    greet<"C++20">();
    // greet<"">();                // ERROR: static assertion failed: name must not be empty
    return 0;
}
