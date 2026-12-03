// 13_4_Scoped_enumerations_enum_classes/4_enums_in_constant_expressions.cpp
// Demonstrates enumerations in constant expressions.
//
// - Enumerators are constant expressions: they can be case labels, array bounds, template
//   arguments, and static_assert operands. They are NOT variables: they have no address (&red fails).
// - A variable of enum type can be constexpr like any other literal type.
// - Converting to the underlying type at compile-time:
//     static_cast<int>(c)                                  any standard
//     static_cast<std::underlying_type_t<E>>(c)            since C++14 (std::underlying_type since C++11)
//     std::to_underlying(c)                                C++23, <utility>, constexpr
// - Initializing an enum from an integer with DIRECT-list-initialization (E e{ 1 };) is allowed
//   since C++17 ONLY for enums with a FIXED underlying type: every enum class, and unscoped enums
//   written as "enum E : int". It is still an error for a plain unscoped enum and for
//   copy-list-initialization (E e = { 1 };).
// - static_cast of an out-of-range value to an enum WITHOUT a fixed underlying type is undefined
//   behavior, so the standard rejects it in a constant expression. GCC 11 and 14 do not diagnose it;
//   do not rely on the compiler here. With a fixed underlying type, every value of that type is valid.
#include <iostream>
#include <string_view>
#include <type_traits>
#include <utility>

enum Color { red, green, blue, colorCount };            // unscoped, no fixed underlying type
enum class Mode : short { fast = 1, slow = 9 };         // scoped, fixed underlying type short
enum Level : int { low, high };                         // unscoped WITH fixed underlying type

constexpr std::string_view colorName(Color c)
{
    switch (c)
    {
    case red:   return "red";                           // enumerators as case labels
    case green: return "green";
    case blue:  return "blue";
    default:    return "???";
    }
}

template <Mode M>
constexpr int cost() { return static_cast<int>(M) * 10; }   // enumerator as a template argument

int main()
{
    int perColor[colorCount]{};                         // enumerator as an array bound
    static_assert(sizeof(perColor) == 3 * sizeof(int));
    static_assert(colorName(green) == "green");
    static_assert(cost<Mode::slow>() == 90);

    constexpr Mode m{ Mode::fast };                     // constexpr enum variable
    static_assert(static_cast<std::underlying_type_t<Mode>>(m) == 1);
    static_assert(std::is_same_v<std::underlying_type_t<Mode>, short>);
#if defined(__cpp_lib_to_underlying)
    static_assert(std::to_underlying(Mode::slow) == 9); // C++23
#endif

    Mode fromInt{ 9 };                                  // OK since C++17: enum class has a fixed underlying type
    Level lv{ 1 };                                      // OK since C++17: fixed underlying type int
    // Color c{ 1 };                                    // ERROR: invalid conversion from 'int' to 'Color'
    // Mode copyInit = { 1 };                           // ERROR: cannot convert 'int' to 'Mode' in initialization
    // auto addr{ &red };                               // ERROR: lvalue required as unary '&' operand

    std::cout << colorName(blue) << ' ' << static_cast<int>(fromInt) << ' ' << lv << ' '
              << cost<Mode::fast>() << '\n';
    return 0;
}
