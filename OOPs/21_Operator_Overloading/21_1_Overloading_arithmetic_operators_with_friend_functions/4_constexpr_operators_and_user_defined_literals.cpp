// 21_1_Overloading_arithmetic_operators_with_friend_functions/4_constexpr_operators_and_user_defined_literals.cpp
// Demonstrates constexpr operator overloads (Sections 2-8) and user-defined literals.
//
// - Overloaded operators are ordinary functions, so they can be constexpr: friend (also "hidden
//   friends" defined inside the class), normal, and member forms alike. A constexpr operator works
//   at compile-time (static_assert, constexpr variables) and at runtime.
// - Operators that MODIFY their operand (+=, prefix/postfix ++) can be constexpr too (C++14): they
//   may change objects created during the constant evaluation.
// - operator<< / operator>> should NOT be constexpr: std::ostream / std::istream are not literal
//   types and their operations are not constexpr. g++ 11 rejects "constexpr operator<<"; g++ 14
//   accepts the declaration (C++23 P2448: in C++20 mode only with a warning), but it can never be
//   evaluated at compile-time, so the keyword is pointless there.
// - User-defined literals (operator"" _suffix) are operator overloads too. constexpr makes them
//   compile-time constants; consteval (C++20) additionally VALIDATES the literal at compile-time.
//   Standard library literals (s, sv, ms, h, ...) are constexpr where the type allows it.
#include <chrono>
#include <iostream>
#include <string_view>

class Cents
{
    int m_cents{};

public:
    constexpr explicit Cents(int cents) : m_cents{ cents } {}
    constexpr int get() const { return m_cents; }

    friend constexpr Cents operator+(Cents a, Cents b) { return Cents{ a.m_cents + b.m_cents }; }   // hidden friend
    constexpr Cents operator-() const { return Cents{ -m_cents }; }                                  // unary member
    constexpr bool operator!() const { return m_cents == 0; }
    constexpr Cents& operator+=(Cents other) { m_cents += other.m_cents; return *this; }            // modifies *this
    constexpr Cents& operator++() { ++m_cents; return *this; }                                       // prefix
    constexpr Cents operator++(int) { Cents old{ *this }; ++m_cents; return old; }                   // postfix
};

constexpr Cents operator*(Cents c, int factor) { return Cents{ c.get() * factor }; }                 // normal function

std::ostream& operator<<(std::ostream& out, Cents c) { return out << c.get() << 'c'; }              // NOT constexpr

constexpr int incrementDemo()
{
    Cents c{ 1 };
    ++c;                        // 2
    Cents old{ c++ };           // old = 2, c = 3
    c += Cents{ 10 };           // 13
    return old.get() * 100 + c.get();
}

// User-defined literals
constexpr long double operator""_km(long double km) { return km * 1000.0L; }        // floating literal
constexpr unsigned long long operator""_KiB(unsigned long long n) { return n * 1024; }   // integer literal

consteval unsigned char operator""_byte(unsigned long long n)                         // validated at compile-time
{
    if (n > 255)
        throw "byte literal out of range";
    return static_cast<unsigned char>(n);
}

int main()
{
    constexpr Cents a{ 5 };
    constexpr Cents b{ 7 };
    static_assert((a + b).get() == 12);
    static_assert((-a).get() == -5 && !Cents{ 0 });
    static_assert((a * 3).get() == 15);
    static_assert(incrementDemo() == 213);

    static_assert(2.5_km == 2500.0L && 4_KiB == 4096);
    constexpr auto mask{ 200_byte };
    static_assert(mask == 200);
    // constexpr auto bad{ 300_byte };             // ERROR: the consteval literal operator rejects 300 at compile-time

    using namespace std::literals;
    constexpr auto timeout{ 1500ms };              // std::chrono literal: constexpr
    constexpr auto name{ "cents"sv };              // std::string_view literal: constexpr
    static_assert(timeout.count() == 1500 && name.size() == 5);

    Cents runtime{ 3 };
    runtime += a;                                  // the same operators at runtime
    std::cout << runtime << ' ' << (a + b) << ' ' << incrementDemo() << ' ' << static_cast<int>(mask) << '\n';
    return 0;
}
