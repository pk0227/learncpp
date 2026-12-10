// 14_1_Introduction_to_classes/5_aggregate_rules_and_data_member_keywords.cpp
// Demonstrates the full aggregate rules, the second struct/class difference (default base access),
// and which declaration keywords a data member can have (see Declaration_Keywords_Cheat_Sheet.md).
//
// - Aggregate rules (C++20): no user-declared or inherited constructors (even "= default" or
//   "= delete" counts since C++20), no private/protected NON-STATIC data members, no virtual
//   functions, no virtual/private/protected base classes. Allowed: member functions, static members
//   (even private), destructors, assignment operators, const and reference members, public bases (C++17).
// - struct vs class differ in TWO defaults: member access (public/private) AND base-class access
//   (struct D : B is public inheritance, class D : B is private inheritance).
// - Data member keywords:
//     const, reference (&)   -> per-object constants (Section 3); they delete copy/move assignment
//     mutable                -> modifiable in const objects (Section 3)
//     volatile               -> every access is a real memory access; the class is no longer a literal type
//     static (+ inline / constexpr / constinit / thread_local) -> one per class (Chapter 15)
//     alignas(N)             -> alignment of the member, which also raises the class's alignment
//     [[no_unique_address]]  -> empty member may take no space (Chapter 24)
//     [[deprecated]], [[maybe_unused]] -> diagnostics (GCC 11 ignores [[maybe_unused]] on members, GCC 14 accepts it)
//     bit-field width (: N)  -> member uses N bits; default member initializer allowed since C++20
//   Not allowed on a non-static data member: constexpr, constinit, inline, extern, thread_local, register,
//   and auto as the type (only static members may use auto).
#include <iostream>
#include <type_traits>
struct Plain { int x; int y; };                    // aggregate
struct WithFunctions                               // still an aggregate
{
    int x;
    int get() const { return x; }                  // member functions are fine
    ~WithFunctions() {}                            // a destructor is fine
private:
    static int s_count;                            // private STATIC member is fine
};
int WithFunctions::s_count{ 0 };
struct DefaultedCtor { int x; DefaultedCtor() = default; };   // C++20: user-declared -> NOT an aggregate
struct WithVirtual { int x; virtual void f() {} };            // virtual function -> NOT an aggregate
struct Base { int a; };
struct PublicBase : Base { int b; };               // C++17: public base allowed -> aggregate
struct PrivateBase : private Base { int b; };      // private base -> NOT an aggregate
int g_target{ 0 };
struct ConstAndRef { const int c; int& r; };       // const and reference members: still an aggregate
static_assert(std::is_aggregate_v<Plain>);
static_assert(std::is_aggregate_v<WithFunctions>);
static_assert(!std::is_aggregate_v<DefaultedCtor>);   // was an aggregate in C++17
static_assert(!std::is_aggregate_v<WithVirtual>);
static_assert(std::is_aggregate_v<PublicBase>);
static_assert(!std::is_aggregate_v<PrivateBase>);
static_assert(std::is_aggregate_v<ConstAndRef>);
static_assert(!std::is_copy_assignable_v<ConstAndRef>);   // const/reference members delete assignment
struct S_Derived : Base {};                        // struct: base is PUBLIC by default
class C_Derived : Base {};                         // class: base is PRIVATE by default
struct Members
{
    alignas(16) int aligned{};                     // member aligned to 16 -> whole struct aligned to 16
    unsigned flags : 3 = 5;                        // bit-field with a default member initializer (C++20)
    [[deprecated("use aligned")]] int old{};       // using it warns
    static inline auto s_name{ "Members" };        // auto allowed only for static members
};
static_assert(alignof(Members) == 16);
struct WithVolatile
{
    volatile int reg{};                            // e.g. a memory-mapped register copy
};
// struct BadConstexpr { constexpr int v = 1; };   // ERROR: non-static data member declared constexpr
// struct BadInline { inline int v = 1; };          // ERROR: data member cannot be inline (only static members)
// struct BadThreadLocal { thread_local int v; };   // ERROR: storage class specified (needs static)
// struct BadAuto { auto v = 1; };                  // ERROR: non-static data member declared with placeholder auto
// struct BadExtern { extern int v; };              // ERROR: storage class specified for v
// constexpr WithVolatile g_volatile{};             // ERROR: not a literal type (volatile member)
// int readPrivateBase() { C_Derived d{}; return d.a; }   // ERROR: a is inaccessible (class inherits privately by default)
int main()
{
    PublicBase pb{ { 1 }, 2 };                     // aggregate init: base first, then own members
    ConstAndRef cr{ 7, g_target };
    S_Derived sd{};
    Members m{};
    std::cout << "PublicBase: " << pb.a << ' ' << pb.b << '\n';
    std::cout << "ConstAndRef: " << cr.c << ' ' << cr.r << '\n';
    std::cout << "struct default public base: " << sd.a << '\n';
    std::cout << "bit-field default: " << m.flags << ", alignof(Members): " << alignof(Members) << '\n';
    std::cout << "static auto member: " << Members::s_name << '\n';
    return 0;
}
