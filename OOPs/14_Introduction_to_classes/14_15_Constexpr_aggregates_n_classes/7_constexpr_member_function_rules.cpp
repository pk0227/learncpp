// 14_15_Constexpr_aggregates_n_classes/7_constexpr_member_function_rules.cpp
// Demonstrates the rules for constexpr member functions.
//
// 1. Declaration and definition must agree: if a member function is defined outside the class
//    with constexpr, the declaration inside the class must also say constexpr (and vice versa).
// 2. A constexpr object is implicitly const, so only const member functions can be called on it.
//    (constexpr member functions are not implicitly const since C++14: see Section 3.)
// 3. Returning a reference or pointer to a member is fine. Note: a top-level const on a returned
//    pointer (const int* const) is ignored by the compiler (-Wextra warns "type qualifiers ignored").
//    Write const int* instead.
// 4. Member function chaining with *this works at compile-time (C++14).
// 5. static member functions can be constexpr too (called as Class::fn()).
// 6. Class templates: before C++23, if a constexpr member function cannot be constexpr for a
//    particular template argument (e.g. it copies a std::string in C++17), it is silently treated
//    as non-constexpr for that type. No error until you try to use it at compile-time.
//    (C++23 P2448 made this the general rule for all constexpr functions.)
#include <iostream>
#include <string>

class Counter
{
    int m_value{};

public:
    constexpr Counter() = default;
    constexpr int get() const;                               // declared constexpr...
    constexpr Counter& add(int n) { m_value += n; return *this; }   // returns *this for chaining
    constexpr const int& ref() const { return m_value; }     // reference to a member
    constexpr const int* ptr() const { return &m_value; }    // pointer to const (no useless top-level const)
    static constexpr int twice(int x) { return 2 * x; }      // static constexpr member function
};

constexpr int Counter::get() const { return m_value; }       // ...and defined constexpr: they agree

struct Mismatch
{
    int f() const;
};
// constexpr int Mismatch::f() const { return 1; }   // ERROR: redeclaration differs in 'constexpr' from previous declaration

template <typename T>
struct Wrapper
{
    T value;
    constexpr T get() const { return value; }
};

constexpr int chained()
{
    Counter c{};
    c.add(1).add(2).add(3);           // chaining during constant evaluation
    return c.get();
}

int main()
{
    static_assert(chained() == 6);
    static_assert(Counter::twice(21) == 42);

    constexpr Counter cc{};
    static_assert(cc.get() == 0);     // const member function: OK on a constexpr object
    // cc.add(1);                     // ERROR: passing 'const Counter' as 'this' argument discards qualifiers

    constexpr Wrapper<int> wi{ 5 };
    static_assert(wi.get() == 5);     // constexpr for int

    Wrapper<std::string> ws{ "text" };            // fine at runtime
    std::cout << ws.get() << '\n';
    // constexpr Wrapper<std::string> cws{ "x" }; // ERROR in C++17 (std::string not literal); in C++20 with
    //                                            // GCC 12+ only an EMPTY string could survive as a constexpr object

    std::cout << chained() << ' ' << *cc.ptr() << ' ' << cc.ref() << '\n';
    return 0;
}
