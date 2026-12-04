// 14_15_Constexpr_aggregates_n_classes/8_consteval_constructor.cpp
// Demonstrates consteval constructors (C++20): values that are VALIDATED AT COMPILE-TIME.
//
// - A consteval constructor is an immediate function: every construction must be a constant
//   expression, so the arguments must be known at compile-time.
// - The OBJECT itself does not have to be constexpr. It can be an ordinary runtime variable,
//   copied and passed around normally. Only the CONSTRUCTOR call runs at compile-time.
// - Combined with throw (see F_Constexpr_functions, Section 7), invalid arguments become compile
//   errors. std::format uses this technique (C++20) to check format strings at compile-time.
#include <iostream>
#include <stdexcept>

class Percent
{
    int m_value{};

public:
    consteval Percent(int value) : m_value{ value }
    {
        if (value < 0 || value > 100)
            throw std::out_of_range{ "Percent must be in [0, 100]" };   // compile error if evaluated
    }
    constexpr int get() const { return m_value; }
};

void printDiscount(Percent p) { std::cout << "discount: " << p.get() << "%\n"; }

int main()
{
    Percent tax{ 18 };                 // ordinary (non-constexpr) object, constructor ran at compile-time
    printDiscount(tax);
    printDiscount(25);                 // implicit conversion: Percent{25} built at compile-time
    tax = Percent{ 5 };                // assignment is a normal runtime operation
    std::cout << "tax now: " << tax.get() << "%\n";

    // Percent bad{ 150 };             // ERROR: expression '<throw-expression>' is not a constant expression
    // int input{ 30 };
    // Percent fromUser{ input };      // ERROR: call to consteval function is not a constant expression
    return 0;
}
