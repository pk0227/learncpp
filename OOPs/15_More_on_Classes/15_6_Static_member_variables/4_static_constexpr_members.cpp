// 15_6_Static_member_variables/4_static_constexpr_members.cpp
// Demonstrates static constexpr data members in detail.
//
// 1. In-class initialization:
//    - static const works in-class only for INTEGRAL and ENUM types.
//    - Any literal type (double, arrays, std::string_view, constexpr classes) needs static constexpr.
//      "static const double d{ 1.5 };" -> error: 'constexpr' needed for in-class initialization.
// 2. C++17: static constexpr data members are implicitly INLINE, so the in-class declaration is
//    also the definition. Before C++17, if the member was ODR-USED (its address taken, or bound to
//    a reference, e.g. passed to std::max(const T&, const T&)), you also needed an out-of-class
//    definition "constexpr int Limits::max;" in ONE .cpp file. Without it: linker error
//    "undefined reference to `Limits::max'" (g++ -std=c++14 -O0).
//    Since C++17 that out-of-class definition is redundant and deprecated (-Wdeprecated warns).
// 3. A static constexpr member of the class's OWN type is not possible inside the class
//    (incomplete type): see Chapter 14, Section 15 for the inline constexpr workaround.
// 4. For mutable class-wide state that must be initialized at compile-time (avoiding the static
//    initialization order fiasco without becoming const), use static constinit (C++20):
//    see F_Constexpr_functions, Section 3.
#include <algorithm>
#include <iostream>
#include <string_view>

class Limits
{
public:
    static constexpr int max{ 100 };                        // integral: const would also work
    static constexpr double ratio{ 1.5 };                   // non-integral: constexpr REQUIRED
    // static const double badRatio{ 1.5 };                 // ERROR: 'constexpr' needed for in-class initialization
    static constexpr int primes[4]{ 2, 3, 5, 7 };           // arrays
    static constexpr std::string_view name{ "Limits" };     // any literal type
    static constinit inline int s_requests{ 0 };            // C++20: compile-time init, but mutable
};

// constexpr int Limits::max;    // pre-C++17: required if Limits::max is odr-used; C++17+: redundant (deprecated)

int main()
{
    static_assert(Limits::max == 100 && Limits::ratio == 1.5);
    static_assert(Limits::primes[3] == 7 && Limits::name.size() == 6);

    const int& ref{ Limits::max };              // odr-use: binds a reference (would need the out-of-class
                                                // definition before C++17)
    int biggest{ std::max(Limits::max, 42) };   // std::max takes const T&: also an odr-use
    ++Limits::s_requests;

    std::cout << ref << ' ' << biggest << ' ' << Limits::name << ' ' << Limits::s_requests << '\n';
    return 0;
}
