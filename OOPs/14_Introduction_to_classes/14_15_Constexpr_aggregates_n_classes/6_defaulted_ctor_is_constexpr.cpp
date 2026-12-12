// 14_15_Constexpr_aggregates_n_classes/6_defaulted_ctor_is_constexpr.cpp
// Demonstrates that implicit AND explicitly defaulted constructors are constexpr automatically,
// and the initialization rules for constexpr constructors.
//
// - An implicitly defined constructor is constexpr if it can be.
// - A constructor defaulted on its first declaration ("Point() = default;") is ALSO constexpr
//   automatically if it can be. Writing "constexpr Point() = default;" is allowed and documents the
//   intent, but it is not required.
// - "If it can be" means: every member and base gets a constexpr initialization. A member whose own
//   default constructor is not constexpr makes the defaulted constructor non-constexpr, and the class
//   is then not a literal type (unless another constexpr constructor exists).
//
// Member initialization in a constexpr constructor:
// - Before C++20: EVERY member had to be initialized (member initializer list or default member
//   initializer). "constexpr S() {}" with an uninitialized int member was a compile error.
// - C++20: a member may be left uninitialized, as long as it is assigned before anything reads it
//   during constant evaluation. A constexpr OBJECT still needs every member initialized.
#include <iostream>

struct Point
{
    int x{ 1 };
    int y{ 2 };
    Point() = default;                 // implicitly constexpr: both members have constant initializers
};

struct NonConstexprDefault
{
    NonConstexprDefault() {}           // user-provided, NOT constexpr
};

struct HasNonConstexprMember
{
    NonConstexprDefault m{};
    int v{ 3 };
    HasNonConstexprMember() = default; // cannot be constexpr: m's constructor is not constexpr
};

struct LateInit
{
    int value;                         // no initializer
    constexpr LateInit() {}            // C++20: OK (C++17: "member 'LateInit::value' must be initialized")
    constexpr void set(int v) { value = v; }
    constexpr int get() const { return value; }
};

constexpr int useLateInit()
{
    LateInit l{};
    l.set(4);                          // assigned before it is read: fine
    return l.get();
    // LateInit bad{}; return bad.get();   // reading before assigning -> "accessing uninitialized member"
}

int main()
{
    constexpr Point p{};               // works: the defaulted constructor is constexpr
    static_assert(p.x == 1 && p.y == 2);

    // constexpr HasNonConstexprMember h{};   // ERROR: the type 'const HasNonConstexprMember' of 'constexpr' variable 'h' is not literal
    static_assert(useLateInit() == 4);
    // constexpr LateInit obj{};              // ERROR: 'LateInit()' is not a constant expression (value left uninitialized)

    std::cout << p.x << ' ' << p.y << ' ' << useLateInit() << '\n';
    return 0;
}
