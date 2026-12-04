// 21_6_Overloading_comparison_operators/2_constexpr_comparisons_and_spaceship.cpp
// Demonstrates constexpr comparison operators and the C++20 three-way comparison (<=>).
//
// - A DEFAULTED operator== or operator<=> (= default) is implicitly constexpr (and noexcept) when
//   the members' comparisons are. It compares members in declaration order.
// - Defaulting operator<=> also gives a defaulted operator==, so all six comparisons work.
// - A USER-WRITTEN operator<=> does NOT generate operator==: == then fails with "no match for
//   'operator=='". Default (or write) operator== separately. (Reason: == can often be implemented
//   much faster than <=>, e.g. by comparing sizes first.)
// - <=> returns a comparison category (std::strong_ordering, std::weak_ordering,
//   std::partial_ordering); comparing it with 0 (< 0, == 0, > 0) is a constant expression too.
// - Because the comparisons are constexpr, C++20 constexpr algorithms can sort user types at
//   compile-time.
#include <algorithm>
#include <array>
#include <compare>
#include <iostream>

struct Point
{
    int x{};
    int y{};
    auto operator<=>(const Point&) const = default;     // gives ==, !=, <, <=, >, >= (all constexpr)
};

struct Version
{
    int major{};
    int minor{};

    constexpr std::strong_ordering operator<=>(const Version& other) const   // user-written <=>
    {
        if (auto byMajor{ major <=> other.major }; byMajor != 0)
            return byMajor;
        return minor <=> other.minor;
    }
    bool operator==(const Version&) const = default;    // needed: a user-written <=> gives no ==
};

struct NoEquality
{
    int v{};
    constexpr std::strong_ordering operator<=>(const NoEquality& o) const { return v <=> o.v; }
};

constexpr std::array<Version, 3> sortedVersions()
{
    std::array<Version, 3> list{ { { 2, 0 }, { 1, 9 }, { 1, 2 } } };
    std::sort(list.begin(), list.end());                 // uses the constexpr operator<
    return list;
}

int main()
{
    static_assert(Point{ 1, 2 } == Point{ 1, 2 } && Point{ 1, 2 } != Point{ 2, 1 });
    static_assert(Point{ 1, 2 } < Point{ 1, 3 });        // x equal, then y decides
    static_assert((Point{ 2, 0 } <=> Point{ 1, 9 }) > 0);
    static_assert(noexcept(Point{} == Point{}));         // defaulted: noexcept too

    static_assert(Version{ 1, 2 } < Version{ 1, 3 } && Version{ 2, 0 } > Version{ 1, 9 });
    static_assert(Version{ 1, 2 } == Version{ 1, 2 });
    static_assert(NoEquality{ 1 } < NoEquality{ 2 });   // <, >, <=, >= come from <=>
    // static_assert(NoEquality{ 1 } == NoEquality{ 1 });   // ERROR: no match for 'operator==' (<=> does not generate ==)

    constexpr auto sorted{ sortedVersions() };
    static_assert(sorted[0] == Version{ 1, 2 } && sorted[2] == Version{ 2, 0 });

    for (const auto& v : sorted)
        std::cout << v.major << '.' << v.minor << ' ';
    std::cout << '\n';
    return 0;
}
