// 21_10_Overloading_typecasts/2_constexpr_typecasts_and_explicit_bool.cpp
// Demonstrates constexpr conversion operators and C++20 conditional explicit, explicit(bool).
//
// - Overloaded typecasts (operator int(), explicit operator bool()) can be constexpr, so
//   conversions of constexpr objects are constant expressions.
// - explicit operator bool is still used automatically in conditions ("contextual conversion"),
//   including if constexpr and static_assert, but not in copy-initialization (bool b = obj;).
// - C++20 explicit(bool): the explicit specifier takes a CONSTANT EXPRESSION, so a template can be
//   explicit for some types and implicit for others. Typical use: a wrapper is implicitly
//   constructible from U exactly when U implicitly converts to the wrapped type (std::pair,
//   std::optional and std::tuple constructors work this way).
// - Converting constructors (Chapter 14) can be constexpr and explicit(bool) as well.
#include <iostream>
#include <type_traits>

class Cents
{
    int m_cents{};

public:
    constexpr Cents(int cents) : m_cents{ cents } {}
    constexpr operator int() const { return m_cents; }                // implicit conversion
    constexpr explicit operator bool() const { return m_cents != 0; } // explicit conversion
};

template <typename T>
struct Wrapper
{
    T value;

    template <typename U>
    constexpr explicit(!std::is_convertible_v<U, T>) Wrapper(U u) : value(u) {}   // conditional explicit
};

struct Flag                                                           // ONLY an explicit operator bool
{
    bool on{};
    constexpr explicit operator bool() const { return on; }
};

struct OnlyExplicit
{
    int v;
    constexpr explicit OnlyExplicit(int x) : v{ x } {}                // int does NOT implicitly convert to this
};

int main()
{
    constexpr Cents c{ 250 };
    constexpr int asInt{ c };                     // constexpr implicit conversion
    static_assert(asInt == 250);
    static_assert(static_cast<bool>(c) && !Cents{ 0 });   // explicit operator bool in constant expressions
    if constexpr (Cents{ 5 })                      // contextual conversion works in if constexpr too
        static_assert(true);
    constexpr bool viaInt = c;                     // compiles! NOT through explicit operator bool, but through the
                                                   // implicit operator int() and then int -> bool. An implicit
                                                   // conversion to int silently defeats explicit operator bool.
    static_assert(viaInt);
    constexpr Flag f{ true };
    static_assert(static_cast<bool>(f));
    // constexpr bool b = f;                       // ERROR: cannot convert 'const Flag' to 'const bool' in initialization

    constexpr Wrapper<double> w1 = 3;              // implicit: int converts to double
    constexpr Wrapper<OnlyExplicit> w2{ 7 };       // direct-initialization: always fine
    // Wrapper<OnlyExplicit> w3 = 7;               // ERROR: conversion from 'int' to non-scalar type requested (explicit(true))
    static_assert(w1.value == 3.0 && w2.value.v == 7);

    std::cout << asInt << ' ' << w1.value << ' ' << w2.value.v << '\n';
    return 0;
}
