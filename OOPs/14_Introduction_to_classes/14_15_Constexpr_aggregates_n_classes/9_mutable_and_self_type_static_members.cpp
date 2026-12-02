// 14_15_Constexpr_aggregates_n_classes/9_mutable_and_self_type_static_members.cpp
// Demonstrates two class-specific constexpr traps.
//
// TRAP 1: mutable members of a constexpr object
// - A constexpr object is const, but its mutable members could change at runtime. So the compiler
//   cannot treat their value as fixed: reading a mutable member of a constexpr object is NOT a
//   constant expression. The other members can still be read.
// - A mutable member of an object created INSIDE the constant evaluation can be read and modified
//   normally (its whole lifetime is inside the evaluation). g++ 11 wrongly rejects this; GCC 14 accepts.
//
// TRAP 2: a static constexpr data member of the class's OWN type
// - Inside its own definition, the class is an incomplete type, so
//       struct Point { int x, y; static constexpr Point origin{ 0, 0 }; };
//   is an error ("has incomplete type").
// - Fix (C++17): declare it const inside the class, define it inline constexpr after the class.
//   The definition is then constexpr and usable in constant expressions.
#include <iostream>

struct Cache
{
    int value{ 10 };
    mutable int hits{ 0 };
};

struct Point
{
    int x{};
    int y{};
    // static constexpr Point origin{ 0, 0 };   // ERROR: 'constexpr const Point Point::origin' has incomplete type
    static const Point origin;                  // declaration inside the class
};
inline constexpr Point Point::origin{ 0, 0 };   // definition after the class is complete (C++17 inline)

#if defined(__GNUC__) && __GNUC__ >= 12
constexpr int mutableInsideEvaluation()
{
    const Cache c{};          // created inside the evaluation
    c.hits = 5;               // modifying a mutable member: fine
    return c.hits;
}
static_assert(mutableInsideEvaluation() == 5);
#endif

int main()
{
    constexpr Cache c{};
    static_assert(c.value == 10);              // non-mutable member: usable
    // static_assert(c.hits == 0);             // ERROR: mutable 'Cache::hits' is not usable in a constant expression
    ++c.hits;                                  // at runtime the mutable member CAN change
    std::cout << "hits at runtime: " << c.hits << '\n';

    static_assert(Point::origin.x == 0);
    std::cout << "origin: " << Point::origin.x << ',' << Point::origin.y << '\n';
    return 0;
}
