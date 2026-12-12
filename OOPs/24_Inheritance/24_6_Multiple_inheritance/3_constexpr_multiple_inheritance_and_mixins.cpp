// 24_6_Multiple_inheritance/3_constexpr_multiple_inheritance_and_mixins.cpp
// Demonstrates multiple inheritance, mixins (CRTP) and the empty base optimization at compile time.
//
// - Ordinary (non-virtual) multiple inheritance works in constexpr: each base is constructed in
//   declaration order, and converting a Derived* to its second base adjusts the pointer to that base
//   subobject. The round trip (Derived* -> Base2* -> Derived* with static_cast) is checked by
//   static_assert.
// - Ambiguous names are still a compile-time error; qualify them (d.Left::id()).
// - Mixins are usually templates (CRTP: class Widget : public Printable<Widget>). Their functions use
//   static_cast<const Derived&>(*this), which is a constant expression, so mixin code can be constexpr.
//   (CRTP compared with virtual functions: Chapter 25, 25_5/3_compile_time_vs_runtime_polymorphism.cpp.)
// - Empty base optimization (EBO): an empty base class (like a stateless mixin) takes no space in
//   the derived object, so sizeof(Derived) can equal the size of its own members. C++20
//   [[no_unique_address]] gives the same saving for an empty MEMBER (composition instead of inheritance).
// - Virtual inheritance (the diamond fix) is different: no constexpr constructors with a virtual base
//   up to C++23 (C++26 P3533 lifts it): Chapter 25, 25_7/2_virtual_bases_and_constexpr.cpp.
#include <iostream>
class Left
{
public:
    constexpr explicit Left(int v) : m_left{ v } {}
    constexpr int id() const { return 1; }
    constexpr int left() const { return m_left; }
private:
    int m_left{};
};
class Right
{
public:
    constexpr explicit Right(int v) : m_right{ v } {}
    constexpr int id() const { return 2; }
    constexpr int right() const { return m_right; }
private:
    int m_right{};
};
class Both : public Left, public Right             // bases constructed in this order: Left, Right
{
public:
    constexpr Both(int l, int r) : Left{ l }, Right{ r } {}
};
constexpr Both g_both{ 3, 4 };
static_assert(g_both.left() == 3 && g_both.right() == 4);
static_assert(g_both.Left::id() == 1 && g_both.Right::id() == 2);   // qualified: no ambiguity
constexpr bool pointerRoundTrip()
{
    Both b{ 5, 6 };
    const Right* r{ &b };                          // implicit upcast: points at the Right subobject
    const Both* back{ static_cast<const Both*>(r) };   // downcast: adjusts the pointer back
    return back == &b && r->right() == 6;
}
static_assert(pointerRoundTrip());
template <typename Derived>
class Scalable                                     // CRTP mixin: adds scaled() to any class with value()
{
public:
    constexpr int scaled(int factor) const { return self().value() * factor; }
private:
    constexpr const Derived& self() const { return static_cast<const Derived&>(*this); }
};
template <typename Derived>
class Comparable                                   // CRTP mixin: adds isLess() using value()
{
public:
    constexpr bool isLess(const Derived& other) const
    {
        return static_cast<const Derived&>(*this).value() < other.value();
    }
};
class Price : public Scalable<Price>, public Comparable<Price>   // two mixins (multiple inheritance)
{
public:
    constexpr explicit Price(int cents) : m_cents{ cents } {}
    constexpr int value() const { return m_cents; }
private:
    int m_cents{};
};
static_assert(Price{ 250 }.scaled(4) == 1000);
static_assert(Price{ 1 }.isLess(Price{ 2 }));
static_assert(sizeof(Price) == sizeof(int));       // EBO: the empty mixin bases take no space
struct EmptyPolicy {};
struct WithMember                                  // empty policy as a member: still takes space
{
    EmptyPolicy policy;
    int value;
};
struct WithNoUniqueAddress                         // C++20: [[no_unique_address]] removes it
{
    [[no_unique_address]] EmptyPolicy policy;
    int value;
};
static_assert(sizeof(WithMember) > sizeof(int));
static_assert(sizeof(WithNoUniqueAddress) == sizeof(int));
// static_assert(g_both.id() == 1);               // ERROR: request for member id is ambiguous
int main()
{
    std::cout << std::boolalpha;
    std::cout << "both bases            : " << g_both.left() << ' ' << g_both.right() << '\n';
    std::cout << "pointer round trip    : " << pointerRoundTrip() << '\n';
    std::cout << "mixins (scaled, less) : " << Price{ 250 }.scaled(4) << ' ' << Price{ 1 }.isLess(Price{ 2 }) << '\n';
    std::cout << "sizeof Price / int    : " << sizeof(Price) << " / " << sizeof(int) << '\n';
    std::cout << "sizeof WithMember / WithNoUniqueAddress: " << sizeof(WithMember) << " / "
              << sizeof(WithNoUniqueAddress) << '\n';
    return 0;
}
