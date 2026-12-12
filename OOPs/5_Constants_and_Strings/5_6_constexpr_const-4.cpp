/*
 * Demonstration: Which constants are usable in constant expressions?
 *
 * RULES:
 * 1. A constexpr variable is ALWAYS usable in constant expressions.
 *    - It must be initialized, and the initializer must be a constant expression.
 *    - Its type must be a literal type (see Chapter 14, Section 15).
 *    - constexpr implies const, but constexpr is NOT part of the type: decltype gives const int.
 * 2. A const variable of INTEGRAL or ENUMERATION type is usable in constant expressions
 *    ONLY if its initializer is a constant expression.
 * 3. A const variable of any other type (double, std::string_view, a struct...) is NEVER usable
 *    in constant expressions, even with a literal initializer. Use constexpr instead.
 * 4. A const variable initialized at runtime is a runtime constant: read-only, not compile-time.
 *
 * NOTE: GCC accepts "int arr[n]" with a runtime n as a non-standard extension (variable length
 * arrays). Compile with -pedantic-errors to see the standard behavior. static_assert is used below
 * because it always requires a real constant expression.
 */
#include <iostream>
#include <type_traits>

enum Color { red, green, blue };

int readValue()
{
    std::cout << "Enter a number: ";
    int x{};
    std::cin >> x;
    return x;
}

int main()
{
    constexpr int ce{ 5 };
    const int ci{ 5 };               // const int + constant initializer -> usable (rule 2)
    const Color cc{ blue };          // const enum + constant initializer -> usable (rule 2)
    const double cd{ 2.5 };          // const double -> NOT usable (rule 3)
    constexpr double ced{ 2.5 };     // constexpr double -> usable (rule 1)
    const int runtimeConst{ readValue() };   // runtime constant (rule 4)

    static_assert(ce == 5);
    static_assert(ci == 5);
    static_assert(cc == blue);
    static_assert(ced == 2.5);
    // static_assert(cd == 2.5);           // ERROR: the value of 'cd' is not usable in a constant expression
    // static_assert(runtimeConst > 0);    // ERROR: the value of 'runtimeConst' is not usable in a constant expression
    // constexpr int bad{ runtimeConst };  // ERROR: same reason
    // constexpr int uninit;               // ERROR: a constexpr variable must be initialized

    static_assert(std::is_same_v<decltype(ce), const int>);  // constexpr is not part of the type

    std::cout << "runtimeConst = " << runtimeConst << ", cd = " << cd << '\n';
    return 0;
}
