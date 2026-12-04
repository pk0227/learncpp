// 13_constexpr_function_body_rules.cpp
// Demonstrates what a constexpr function body may contain, standard by standard.
// Compile with -std=c++20 (every function below is valid C++20).
//
// C++11: body = exactly one return statement (plus typedefs, using, static_assert).
//        Loops had to be written as recursion, branches as ?:
// C++14: local variables, loops, if/switch, multiple returns, void return type,
//        modifying local variables and members of objects created during the evaluation
// C++20: uninitialized local variables (must be assigned before being read),
//        try/catch blocks (as long as nothing is thrown during constant evaluation),
//        changing the active member of a union, virtual functions, dynamic_cast, typeid,
//        transient new/delete (see 15_transient_allocation.cpp), asm (if not evaluated)
// C++23: goto and labels, static and thread_local variables, variables of non-literal types
//        (allowed to APPEAR; constant evaluation fails if it actually reaches them),
//        static constexpr locals usable during constant evaluation (P2647),
//        no requirement that some argument values produce a constant expression (P2448)
//        -> needs GCC 13+; g++ 11 rejects these, so they appear only as comments below.
// Never: coroutines (co_await, co_yield, co_return).
#include <iostream>

constexpr int factorial11(int n) { return n <= 1 ? 1 : n * factorial11(n - 1); }   // C++11 style

constexpr int factorial14(int n)                // C++14 style: locals + loop
{
    int result{ 1 };
    for (int i{ 2 }; i <= n; ++i)
        result *= i;
    return result;
}

constexpr void increment(int& value) { ++value; }   // C++14: void return, modifies its argument

constexpr int usesIncrement()
{
    int v{ 1 };                 // object created during this evaluation: may be modified
    increment(v);
    return v;
}

constexpr int uninitializedLocal(bool b)        // C++20: no initializer needed...
{
    int x;
    x = b ? 10 : 20;            // ...as long as it is assigned before it is read
    return x;
}

constexpr int withTryCatch(int x)               // C++20: try/catch allowed
{
    try { return x * 2; }
    catch (...) { return -1; }  // fine: nothing is thrown during constant evaluation
}

union IntOrFloat { int i; float f; };

constexpr float switchUnionMember()             // C++20: change the active member
{
    IntOrFloat u{ .i = 1 };     // designated initializer (C++20): i is active
    u.f = 2.5f;                 // f becomes the active member
    return u.f;                 // reading the ACTIVE member is fine
    // return u.i;              // reading an INACTIVE member is UB -> error in constant evaluation
}

struct Shape  { constexpr virtual int sides() const { return 0; } };     // C++20: constexpr virtual
struct Square : Shape { constexpr int sides() const override { return 4; } };

constexpr int sidesThroughBase()
{
    Square sq{};
    const Shape& base{ sq };
    const Square* back{ dynamic_cast<const Square*>(&base) };           // C++20: dynamic_cast
    return back ? base.sides() : -1;                                    // virtual dispatch at compile-time
}

// C++23 additions. Compiled only where the compiler supports them (GCC 13+ with -std=c++23),
// selected with the __cpp_constexpr feature-test macro (202110L: P2242, 202211L: P2647).
#if __cpp_constexpr >= 202211L
#define HAS_CPP23_CONSTEXPR 1
constexpr int counter(bool runtimeOnly)
{
    if (runtimeOnly) { static int calls{}; return ++calls; }   // allowed to appear...
    return 0;                                                  // ...but compile-time calls must not reach it
}
constexpr int lookup(int i) { static constexpr int t[]{ 1, 2, 3 }; return t[i]; }   // usable at compile-time

constexpr int withGoto(bool jump)
{
    if (jump) goto done;        // goto allowed to appear (C++23)...
    return 0;
done:
    return 1;                   // ...but a compile-time call must not execute it
}
// constexpr int bad{ counter(true) };   // ERROR: control passes through definition of 'calls' with static storage duration
#else
#define HAS_CPP23_CONSTEXPR 0
#endif

int main()
{
    static_assert(factorial11(5) == 120);
    static_assert(factorial14(5) == 120);
    static_assert(usesIncrement() == 2);
    static_assert(uninitializedLocal(true) == 10);
    static_assert(withTryCatch(4) == 8);
    static_assert(switchUnionMember() == 2.5f);
    static_assert(sidesThroughBase() == 4);
#if HAS_CPP23_CONSTEXPR
    static_assert(counter(false) == 0);
    static_assert(lookup(1) == 2);
    static_assert(withGoto(false) == 0);
    std::cout << "C++23 checks passed; runtime counter: " << counter(true) << counter(true) << '\n';  // 12
#else
    std::cout << "C++23 constexpr checks skipped (compiler lacks P2242/P2647)\n";
#endif
    std::cout << "all compile-time checks passed\n";
    return 0;
}
