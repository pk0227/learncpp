// 20_1_Function_Pointers/4_constexpr_function_pointers.cpp
// Demonstrates function pointers, callbacks and dispatch tables inside constant expressions.
//
// - A function's address is a constant expression, so a function pointer can be constexpr (C++11):
//       constexpr int (*fcnPtr)(int){ &square };
//   Calling through it is a constant expression if the function it points to is constexpr.
// - A constexpr pointer to a NON-constexpr function is allowed (the address is constant), but calling
//   it at compile time is an error ("call to non-constexpr function").
// - Callbacks work at compile time: a constexpr selectionSort taking bool (*)(int, int) can sort a
//   std::array inside static_assert (std::swap is constexpr since C++20).
// - A constexpr std::array of function pointers is a compile-time dispatch table; indexing it with a
//   runtime value gives a cheap runtime switch.
// - Default arguments are still not applied through a function pointer: pd(1) for int(*)(int, int) is
//   a compile error, at compile time as at runtime.
// - std::function is NOT a literal type (it may allocate and type-erases its target), so it cannot be
//   used in constant expressions (C++20: "std::function<int(int)> is not literal"; C++23 allows the
//   declaration in a constexpr function but calling it at compile time still fails). For compile-time
//   callbacks use function pointers, lambdas, or a template parameter.
// - Lambdas are implicitly constexpr when possible (C++17), and a captureless lambda converts to a
//   function pointer in a constant expression.
#include <array>
#include <cstddef>
#include <functional>
#include <iostream>
#include <utility>
constexpr int square(int x) { return x * x; }
constexpr int twice(int x) { return 2 * x; }
int runtimeOnly(int x) { return x + 1; }           // not constexpr
constexpr int (*g_squarePtr)(int){ &square };      // constexpr function pointer
constexpr auto g_twicePtr{ twice };                // auto deduces int (*)(int)
static_assert(g_squarePtr(3) == 9);                // call through the pointer at compile time
static_assert(g_twicePtr(4) == 8);
static_assert((*g_squarePtr)(5) == 25);            // explicit dereference works too
constexpr int (*g_runtimePtr)(int){ runtimeOnly }; // OK: the ADDRESS is a constant
using Operation = int (*)(int);
constexpr std::array<Operation, 3> g_table{ square, twice, [](int x) { return x - 1; } };   // lambda -> pointer
static_assert(g_table[0](6) == 36 && g_table[1](6) == 12 && g_table[2](6) == 5);
constexpr bool ascending(int a, int b) { return a < b; }
constexpr bool descending(int a, int b) { return a > b; }
constexpr std::array<int, 5> selectionSort(std::array<int, 5> arr, bool (*comparisonFcn)(int, int) = ascending)
{
    for (std::size_t start{ 0 }; start < arr.size(); ++start)
    {
        std::size_t best{ start };
        for (std::size_t current{ start + 1 }; current < arr.size(); ++current)
            if (comparisonFcn(arr[current], arr[best]))   // callback invoked at compile time
                best = current;
        std::swap(arr[start], arr[best]);
    }
    return arr;
}
constexpr std::array g_up{ selectionSort({ 3, 5, 1, 4, 2 }) };              // default callback
constexpr std::array g_down{ selectionSort({ 3, 5, 1, 4, 2 }, descending) };
static_assert(g_up == std::array{ 1, 2, 3, 4, 5 });
static_assert(g_down == std::array{ 5, 4, 3, 2, 1 });
template <typename Callback>
constexpr int applyTwice(Callback fcn, int x) { return fcn(fcn(x)); }       // template: any callable
static_assert(applyTwice(square, 3) == 81);
static_assert(applyTwice([](int v) { return v + 10; }, 1) == 21);           // constexpr lambda
constexpr int addDefault(int x, int y = 10) { return x + y; }
constexpr int (*g_addPtr)(int, int){ addDefault };
static_assert(g_addPtr(1, 2) == 3);
// static_assert(g_runtimePtr(1) == 2);                                     // ERROR: call to non-constexpr function runtimeOnly
// static_assert(g_addPtr(1) == 11);                                        // ERROR: too few arguments (no default args through a pointer)
// constexpr std::function<int(int)> g_fn{ square };                        // ERROR: std::function is not a literal type
int main()
{
    int choice{};
    std::cout << "Pick an operation (0 square, 1 twice, 2 minus one): ";
    std::cin >> choice;
    if (choice < 0 || choice > 2)
        choice = 0;
    std::cout << "table[" << choice << "](7) = " << g_table[static_cast<std::size_t>(choice)](7) << '\n';   // runtime index, compile-time table
    std::cout << "sorted at compile time: ";
    for (int x : g_down)
        std::cout << x << ' ';
    std::cout << "\nruntime-only through constexpr pointer: " << g_runtimePtr(1) << '\n';
    std::function<int(int)> fn{ square };          // std::function is fine at runtime
    std::cout << "std::function at runtime: " << fn(9) << '\n';
    return 0;
}
