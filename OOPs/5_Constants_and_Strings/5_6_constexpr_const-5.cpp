/*
 * Demonstration: When is the compiler REQUIRED to evaluate at compile-time?
 *
 * The standard calls these "manifestly constant-evaluated" contexts. In them, the compiler MUST
 * evaluate at compile-time (or report an error). std::is_constant_evaluated() returns true there.
 *
 * Required contexts (constant expression required):
 *   - initializer of a constexpr variable
 *   - static_assert condition
 *   - array bound, template argument, case label, enumerator value, bit-field width, alignas
 *   - noexcept(expr) specifier, explicit(bool), if constexpr condition
 *   - calls to consteval functions
 * Contexts where the compiler must TRY compile-time evaluation first:
 *   - initializer of a const integral/enum variable (so the variable can be usable in constant expressions)
 *   - initializer of a variable with static or thread storage duration (global, static local):
 *     if the initializer is a constant expression, the variable gets "constant initialization"
 *     (no runtime initialization code, no initialization order problems)
 * Everywhere else (e.g. a non-const local variable), compile-time evaluation is only an
 * optional optimization, and std::is_constant_evaluated() returns false.
 */
#include <iostream>
#include <type_traits>

constexpr int whereAmI()
{
    return std::is_constant_evaluated() ? 1 : 0;   // 1 = compile-time context, 0 = runtime context
}

int g_global{ whereAmI() };        // static storage + constant initializer -> constant initialization

int main()
{
    int nonConstLocal{ whereAmI() };            // not required -> runtime context (0)
    const int constLocal{ whereAmI() };         // const integral -> compile-time (1)
    constexpr int constexprLocal{ whereAmI() }; // required -> compile-time (1)
    static int staticLocal{ whereAmI() };       // static storage -> constant initialization (1)
    const double constDouble{ whereAmI() * 1.0 };  // const double is never usable in constant
                                                   // expressions, so no compile-time attempt (0)

    std::cout << "non-const local : " << nonConstLocal << '\n'
              << "const int local : " << constLocal << '\n'
              << "constexpr local : " << constexprLocal << '\n'
              << "static local    : " << staticLocal << '\n'
              << "global          : " << g_global << '\n'
              << "const double    : " << constDouble << '\n';

    int arr[whereAmI() + 2]{};                  // array bound: required context
    static_assert(sizeof(arr) == 3 * sizeof(int));
    return 0;
}
