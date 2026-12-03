// 24_1_Order_of_construction_of_derived_classes/2_constexpr_order_of_construction.cpp
// Proves the order of construction and destruction in an inheritance chain at compile time.
//
// - The rules are the same in constant evaluation as at runtime:
//     construction: most-base class first (A, then B, then C)
//     destruction : reverse order (C, then B, then A)
// - Constructors could log into an object passed by reference since C++14 (constexpr constructors
//   with bodies). Destructors can do it since C++20 (constexpr destructors), so the full order can be
//   checked with static_assert. Before C++20 only the construction half can be tested this way.
// - Each class in the chain must be a literal type: constexpr constructor(s), and (C++20) a constexpr
//   destructor. A non-constexpr constructor anywhere in the chain blocks constant evaluation
//   (24_2_.../4_constexpr_derived_constructors.cpp).
#include <iostream>
struct Log                                         // fixed-size event log usable at compile time
{
    char events[6]{};
    int count{};
    constexpr void add(char c) { events[count++] = c; }
};
class A
{
public:
    constexpr explicit A(Log& log) : m_log{ &log } { m_log->add('A'); }
    constexpr ~A() { m_log->add('a'); }            // lowercase = destructor
protected:
    Log* m_log{};
};
class B : public A
{
public:
    constexpr explicit B(Log& log) : A{ log } { m_log->add('B'); }
    constexpr ~B() { m_log->add('b'); }
};
class C : public B
{
public:
    constexpr explicit C(Log& log) : B{ log } { m_log->add('C'); }
    constexpr ~C() { m_log->add('c'); }
};
constexpr Log runChain()
{
    Log log{};
    {
        C c{ log };                                // constructs A, B, C
    }                                              // destroys C, B, A
    return log;
}
constexpr Log g_log{ runChain() };
static_assert(g_log.count == 6);
static_assert(g_log.events[0] == 'A' && g_log.events[1] == 'B' && g_log.events[2] == 'C');   // base first
static_assert(g_log.events[3] == 'c' && g_log.events[4] == 'b' && g_log.events[5] == 'a');   // reverse
int main()
{
    std::cout << "construction/destruction order (computed at compile time): ";
    for (int i{ 0 }; i < g_log.count; ++i)
        std::cout << g_log.events[i] << ' ';
    std::cout << '\n';
    return 0;
}
