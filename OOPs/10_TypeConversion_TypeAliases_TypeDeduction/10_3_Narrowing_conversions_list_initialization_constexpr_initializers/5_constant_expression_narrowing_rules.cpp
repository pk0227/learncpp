// 10_3_Narrowing_conversions_list_initialization_constexpr_initializers/5_constant_expression_narrowing_rules.cpp
// Demonstrates the exact "constant expression" exceptions to the narrowing rules of
// list-initialization ({}), and how GCC reports narrowing from runtime values.
//
// The exception applies when the SOURCE is a constant expression. That includes:
//   - literals (100, 3.0), constexpr variables, enumerators
//   - plain const integral/enum variables with a constant initializer (const int n{ 100 };)
// It does NOT apply to const variables initialized at runtime.
//
// Per conversion kind (C++ standard [dcl.init.list]):
//   floating -> integer          : ALWAYS narrowing, even for constants (int i{ 3.0 } is an error)
//   double -> float              : allowed for a constant whose value is within float's RANGE,
//                                  even if it is not exactly representable (float f{ 0.1 } is OK)
//   integer -> floating          : allowed for a constant only if it converts back to the SAME value
//                                  (float f{ 16777217 } is an error: 2^24 + 1 is not exact in float)
//   integer -> smaller/unsigned  : allowed for a constant whose value fits (unsigned u{ -5 } is an error)
//   pointer -> bool              : narrowing since C++20 (P1957; GCC applies it in older modes too)
//
// Runtime (non-constant) sources: the standard says the program is ill-formed for EVERY narrowing
// conversion, whatever the value. GCC (11 and 14) only reports a WARNING [-Wnarrowing] by default.
// Make it an error with -Werror=narrowing (or -pedantic-errors), which is recommended.
#include <iostream>

enum Code { big = 300 };

int readValue() { return 100; }

int main()
{
    const int constInt{ 100 };                // const with constant initializer: a constant expression
    unsigned char a{ constInt };              // OK: value 100 fits
    constexpr double tenth{ 0.1 };
    float b{ tenth };                         // OK: within float's range (precision loss is allowed)
    constexpr long double ld{ 1.5L };
    double c{ ld };                           // OK: same rule for long double -> double

    // int d{ 3.0 };                          // ERROR: narrowing conversion of '3.0e+0' from 'double' to 'int'
    // constexpr double huge{ 1e40 };
    // float e{ huge };                       // ERROR: narrowing conversion of '1.0e+40' from 'double' to 'float'
    // float f{ 16777217 };                   // ERROR: narrowing conversion of '16777217' from 'int' to 'float'
    // unsigned g{ -5 };                      // ERROR: narrowing conversion of '-5' from 'int' to 'unsigned int'
    // unsigned char h{ big };                // ERROR: narrowing conversion of 'big' from 'unsigned int' to 'unsigned char'

    const int runtimeConst{ readValue() };    // const, but initialized at runtime: NOT a constant expression
    unsigned char i{ runtimeConst };          // narrowing: GCC WARNING by default, error with -Werror=narrowing
    int x{ 7 };
    int* p{ &x };
    bool j{ p };                              // pointer -> bool: narrowing (C++20), GCC WARNING by default

    int k = 3.14;                             // NOT list-initialization: no narrowing check at all,
                                              // silently truncates to 3 (-Wconversion warns)

    std::cout << static_cast<int>(a) << ' ' << b << ' ' << c << ' ' << static_cast<int>(i) << ' '
              << j << ' ' << k << '\n';
    return 0;
}
