// 24_2_Constructors_n_initialization_of_derived_classes/4_constexpr_derived_constructors.cpp
// Demonstrates constexpr constructors in derived classes, inherited constructors and aggregates
// with base classes.
//
// - A derived class's constexpr constructor initializes its base through the member initializer list,
//   as usual. The base constructor it calls must itself be constexpr for the object to be created at
//   compile time. Every base class must be a literal type, otherwise the derived class is not one.
//     C++20 and earlier: a constexpr constructor that calls a non-constexpr base constructor is an
//       error at its definition ("call to non-constexpr function").
//     C++23 (P2448): the definition is allowed, but creating a constexpr object with it still fails.
// - Inherited constructors (using Base::Base;) keep the constexpr-ness (and explicit-ness) of the base
//   constructor, so they work for constexpr objects. Derived members get their default member
//   initializers.
// - C++17: a class with public base classes can still be an AGGREGATE (no user-declared constructors,
//   no virtual functions, no virtual/private/protected bases). It is initialized with the base first:
//       constexpr Point3D p{ { 1, 2 }, 3 };      // base Point2D{1, 2}, then z = 3
//   Brace elision also allows { 1, 2, 3 }.
// - C++20 designated initializers can name only the class's OWN members, never base members:
//       Point3D{ .z = 3 }            OK (base is value-initialized; -Wextra warns
//                                    "missing initializer for member Point3D::Point2D", expected here)
//       Point3D{ .x = 1, .z = 3 }    does not compile ("has no non-static data member named 'x'")
// - Base members cannot be initialized in the derived member initializer list; use the base constructor.
#include <iostream>
class Entity
{
public:
    constexpr explicit Entity(int id) : m_id{ id } {}
    constexpr int id() const { return m_id; }
private:
    int m_id{};
};
class Player : public Entity
{
public:
    constexpr Player(int id, int score) : Entity{ id }, m_score{ score } {}   // base constructor runs first
    constexpr int score() const { return m_score; }
private:
    int m_score{};
};
class Boss : public Player                         // chain: Boss -> Player -> Entity
{
public:
    constexpr Boss(int id, int score, int health) : Player{ id, score }, m_health{ health } {}
    constexpr int health() const { return m_health; }
private:
    int m_health{};
};
constexpr Boss g_boss{ 7, 100, 500 };              // whole chain constructed at compile time
static_assert(g_boss.id() == 7 && g_boss.score() == 100 && g_boss.health() == 500);
class NamedEntity : public Entity
{
public:
    using Entity::Entity;                          // inherited constructor: constexpr and explicit, like Entity's
    constexpr int level() const { return m_level; }
private:
    int m_level{ 1 };                              // default member initializer is used
};
constexpr NamedEntity g_named{ 42 };
static_assert(g_named.id() == 42 && g_named.level() == 1);
struct Point2D                                     // aggregate base
{
    int x{};
    int y{};
};
struct Point3D : Point2D                           // C++17: still an aggregate
{
    int z{};
};
constexpr Point3D g_p1{ { 1, 2 }, 3 };             // base first, then own members
constexpr Point3D g_p2{ 1, 2, 3 };                 // brace elision
constexpr Point3D g_p3{ .z = 9 };                  // designated: only own members (base value-initialized)
static_assert(g_p1.x == 1 && g_p1.z == 3);
static_assert(g_p2.y == 2);
static_assert(g_p3.x == 0 && g_p3.z == 9);
class LegacyBase                                   // non-constexpr constructor
{
public:
    explicit LegacyBase(int v) : m_v{ v } {}
private:
    int m_v{};
};
class LegacyUser : public LegacyBase
{
public:
    using LegacyBase::LegacyBase;                  // inherited, but NOT constexpr
};
// class Wrapper : public LegacyBase { public: constexpr Wrapper() : LegacyBase{ 1 } {} }; constexpr Wrapper g_w{};   // ERROR: base constructor is not constexpr
// constexpr LegacyUser g_legacy{ 1 };            // ERROR: not a literal type (inherited non-constexpr constructor)
// constexpr Point3D g_bad{ .x = 1, .z = 3 };     // ERROR: designated initializer cannot name a base member
int main()
{
    LegacyUser runtimeOnly{ 5 };                   // fine at runtime
    (void)runtimeOnly;
    std::cout << "boss (compile time)  : id " << g_boss.id() << ", score " << g_boss.score()
              << ", health " << g_boss.health() << '\n';
    std::cout << "inherited ctor       : id " << g_named.id() << ", level " << g_named.level() << '\n';
    std::cout << "aggregate with base  : " << g_p1.x << ' ' << g_p1.y << ' ' << g_p1.z << '\n';
    return 0;
}
