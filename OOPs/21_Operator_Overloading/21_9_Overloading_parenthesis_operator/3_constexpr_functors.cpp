// 21_9_Overloading_parenthesis_operator/3_constexpr_functors.cpp
// Demonstrates constexpr functors (classes with an overloaded operator()).
//
// - operator() can be constexpr. A constexpr functor object can then be called in constant
//   expressions: in static_assert, to initialize constexpr variables, even to compute a template
//   argument.
// - Because a functor stores state in members, the state of a constexpr functor is fixed at
//   compile-time (e.g. Scale{ 3 } always multiplies by 3).
// - Lambdas are compiler-generated functors; their operator() is implicitly constexpr since C++17
//   (F_Constexpr_functions, Section 6).
// - C++23: static operator() for functors with no state: no hidden this, so calls can be cheaper,
//   and it can be called as Type::operator()(args) (GCC 13+, __cpp_static_call_operator).
// - Functors are often passed to constexpr algorithms (C++20), e.g. std::count_if, at compile-time.
#include <algorithm>
#include <array>
#include <iostream>

struct Scale
{
    int factor{};
    constexpr int operator()(int x) const { return factor * x; }
};

struct IsEven
{
    constexpr bool operator()(int x) const { return x % 2 == 0; }
};

template <int N>
struct Fixed { static constexpr int value{ N }; };

#if defined(__cpp_static_call_operator) && __cpp_static_call_operator >= 202207L
struct Add
{
    static constexpr int operator()(int a, int b) { return a + b; }   // C++23 static call operator
};
static_assert(Add{}(2, 3) == 5 && Add::operator()(1, 1) == 2);
#endif

int main()
{
    constexpr Scale triple{ 3 };
    static_assert(triple(14) == 42);
    using Twelve = Fixed<Scale{ 3 }(4)>;                     // functor call as a template argument
    static_assert(Twelve::value == 12);

    constexpr std::array values{ 1, 2, 3, 4, 5, 6 };
    static_assert(std::count_if(values.begin(), values.end(), IsEven{}) == 3);   // C++20 constexpr algorithm

    constexpr auto lambdaFunctor{ [](int x) { return x + 1; } };   // a lambda is a functor too
    static_assert(lambdaFunctor(41) == 42);

    int runtime{ 5 };
    std::cout << triple(runtime) << ' ' << Twelve::value << ' ' << lambdaFunctor(runtime) << '\n';
    return 0;
}
