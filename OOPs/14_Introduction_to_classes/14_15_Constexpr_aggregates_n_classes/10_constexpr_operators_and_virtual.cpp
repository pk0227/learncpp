// 14_15_Constexpr_aggregates_n_classes/10_constexpr_operators_and_virtual.cpp
// Demonstrates constexpr beyond constructors and getters: operators, copies, and virtual functions.
//
// - Overloaded operators are ordinary functions, so they can be constexpr (Chapter 21).
// - Defaulted comparison operators (C++20: operator== and operator<=> = default) are constexpr
//   automatically when possible, like defaulted constructors.
// - User-defined literals (operator"") can be constexpr, giving typed compile-time constants.
// - Implicit copy/move constructors and assignment operators are constexpr when possible, so
//   constexpr objects can be copied into other constexpr objects, and objects created during
//   constant evaluation can be assigned.
// - C++20: virtual functions can be constexpr, and virtual dispatch works at compile-time.
//   A constexpr function may override a non-constexpr one and vice versa.
//   (More: F_Constexpr_functions/13_constexpr_function_body_rules.cpp)
#include <compare>
#include <iostream>

struct Vec2
{
    int x{};
    int y{};

    constexpr Vec2 operator+(const Vec2& other) const { return { x + other.x, y + other.y }; }
    bool operator==(const Vec2&) const = default;            // implicitly constexpr (C++20)
    auto operator<=>(const Vec2&) const = default;           // implicitly constexpr (C++20)
};

struct Meters { long double value; };
constexpr Meters operator""_km(long double km) { return Meters{ km * 1000.0L }; }   // user-defined literal

struct Shape
{
    // A polymorphic base class should normally have a virtual destructor (Chapter 25).
    // C++20 allows it to be constexpr: "constexpr virtual ~Shape() = default;".
    // g++ 11 bug: with a virtual base destructor, the derived class's IMPLICIT destructor is rejected
    // ("virtual constexpr Triangle::~Triangle() used before its definition"). The line below is enabled
    // only on GCC 12+ (verified on GCC 14). Another workaround is a user-provided
    // "constexpr ~Triangle() override {}" in the derived class (Chapter 25).
#if !defined(__GNUC__) || __GNUC__ >= 12
    constexpr virtual ~Shape() = default;
#endif
    constexpr virtual int corners() const { return 0; }
};
struct Triangle : Shape
{
    constexpr int corners() const override { return 3; }
};

constexpr int cornersOf(const Shape& s) { return s.corners(); }   // virtual call

constexpr int copyAndAssign()
{
    Vec2 a{ 1, 2 };
    Vec2 b{ a };          // constexpr copy construction
    b = Vec2{ 5, 6 };     // constexpr move assignment
    return b.x + a.y;     // 5 + 2
}

int main()
{
    constexpr Vec2 a{ 1, 2 };
    constexpr Vec2 b{ 3, 4 };
    constexpr Vec2 sum{ a + b };                  // constexpr operator+
    static_assert(sum == Vec2{ 4, 6 });           // defaulted operator==
    static_assert(a < b);                         // defaulted operator<=>

    constexpr Vec2 copy{ sum };                   // copy of a constexpr object
    static_assert(copy.y == 6);
    static_assert(copyAndAssign() == 7);

    constexpr Meters m{ 2.5_km };
    static_assert(m.value == 2500.0L);

    static_assert(cornersOf(Triangle{}) == 3);    // virtual dispatch at compile-time (C++20)

    std::cout << sum.x << ',' << sum.y << ' ' << static_cast<double>(m.value) << "m "
              << cornersOf(Triangle{}) << '\n';
    return 0;
}
