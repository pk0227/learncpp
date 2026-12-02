// 19_constinit_rules.cpp
// Demonstrates the detailed rules of constinit (C++20), beyond 9_constinit_usage.cpp.
//
// - Only for variables with STATIC or THREAD storage duration (globals, static locals,
//   static data members, thread_local). Not for ordinary local variables.
// - The initializer must be a constant initializer, otherwise it is a compile ERROR
//   (without constinit, the same variable would silently fall back to runtime initialization).
// - constinit does NOT imply const. Because the variable may change at runtime, its value can NOT
//   be read in other constant expressions (not even by another constinit variable).
// - constinit and constexpr cannot be combined (constexpr already guarantees constant
//   initialization). constinit const is allowed: compile-time initialized and read-only.
// - constinit may be put on an extern DECLARATION too. Code in other files then knows the
//   variable needs no runtime initialization, so it can skip initialization checks.
//   This matters most for thread_local variables, whose access otherwise goes through a
//   hidden initialization check on every use.
// - constinit only covers INITIALIZATION. It does not change destruction: an object with a
//   non-trivial destructor is still destroyed at program exit, in reverse order.
#include <iostream>

constexpr int startValue() { return 100; }

constinit int g_counter{ startValue() };                 // compile-time init, mutable
constinit const int g_limit{ 500 };                      // compile-time init, read-only
constinit thread_local int t_perThread{ 7 };             // one per thread, no lazy-init check

extern constinit int g_declaredHere;                     // declaration with constinit

struct Logger
{
    constexpr Logger(int level) : m_level{ level } {}    // constexpr constructor: constant init possible
    ~Logger() { std::cout << "Logger destroyed at exit\n"; }  // non-trivial destructor is fine
    int m_level;
};
constinit Logger g_logger{ 2 };

// int readValue();
// constinit int g_bad{ readValue() };         // ERROR: 'constinit' variable does not have a constant initializer
// constinit int g_copy{ g_counter };          // ERROR: g_counter is not usable in a constant expression
// constinit constexpr int g_both{ 1 };        // ERROR: can use at most one of 'constinit' and 'constexpr'

int main()
{
    // constinit int local{ 1 };               // ERROR: only for static or thread storage duration
    constinit static int callCount{ 0 };       // OK: static local
    ++callCount;

    ++g_counter;                               // mutable at runtime
    ++t_perThread;
    std::cout << g_counter << ' ' << g_limit << ' ' << t_perThread << ' '
              << g_declaredHere << ' ' << g_logger.m_level << ' ' << callCount << '\n';
    return 0;
}

constinit int g_declaredHere{ 3 };             // definition
