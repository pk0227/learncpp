// 23_2_Aggregation/3_constexpr_aggregation_and_reference_wrapper.cpp
// Demonstrates aggregation (the whole points to parts it does not own) in constant expressions,
// and constexpr std::reference_wrapper.
//
// - An aggregation stores pointers or references to parts that live elsewhere. For a constexpr
//   OBJECT, those pointers/references must be constant expressions themselves, which means the
//   parts must have static storage duration (globals, static members, constexpr globals):
//       constexpr Teacher g_teacher{ 5 };
//       constexpr Department g_dept{ &g_teacher };   // OK: address of a static object
//   Pointing a constexpr object at a LOCAL variable is an error ("is not a constant expression"),
//   because a local's address is different on every call.
// - Inside a constexpr function there is no such restriction: wholes and parts can both be locals,
//   because they all live during the same evaluation.
// - Returning the address of a local (a dangling aggregation) is caught at compile time
//   (GCC 14: "accessing 'local' outside its lifetime"; g++ 11: "dereferencing a null pointer").
//   GCC also warns "address of local variable 'local' returned" when compiling danglingPart() below;
//   that warning is expected in this file.
// - std::reference_wrapper, std::ref and std::cref are constexpr since C++20 (P1032). In C++17 a
//   std::array<std::reference_wrapper<T>, N> in a constexpr function is "not literal".
// - Aggregation vs aggregate: an AGGREGATE is a kind of class that can use aggregate initialization
//   (see the Readme). It has nothing to do with the aggregation relationship.
#include <array>
#include <functional>
#include <iostream>
struct Teacher
{
    int id{};
};
class Department                                   // aggregation through a pointer
{
public:
    constexpr explicit Department(const Teacher* teacher) : m_teacher{ teacher } {}
    constexpr int teacherId() const { return m_teacher ? m_teacher->id : -1; }
private:
    const Teacher* m_teacher{};                    // does not own the teacher
};
class Club                                         // aggregation through a reference
{
public:
    constexpr explicit Club(const Teacher& leader) : m_leader{ leader } {}
    constexpr int leaderId() const { return m_leader.id; }
private:
    const Teacher& m_leader;
};
constexpr Teacher g_teacher{ 5 };                  // the part, static storage
constexpr Department g_dept{ &g_teacher };         // constexpr whole pointing at it
constexpr Club g_club{ g_teacher };                // and one referencing it
constexpr Department g_empty{ nullptr };
static_assert(g_dept.teacherId() == 5 && g_club.leaderId() == 5 && g_empty.teacherId() == -1);
constexpr int sharedPart()
{
    Teacher shared{ 7 };                           // one part ...
    Department a{ &shared };                       // ... in two wholes (aggregation allows sharing)
    Department b{ &shared };
    shared.id = 8;                                 // both wholes see the change
    return a.teacherId() + b.teacherId();          // 16
}
static_assert(sharedPart() == 16);
constexpr int referenceWrapperDemo()               // C++20: constexpr std::reference_wrapper
{
    Teacher a{ 1 };
    Teacher b{ 2 };
    std::array<std::reference_wrapper<Teacher>, 2> staff{ std::ref(a), std::ref(b) };   // "array of references"
    staff[0].get().id = 10;                        // modifies a through the wrapper
    staff[0] = std::ref(b);                        // re-seat the wrapper (a plain reference cannot)
    return a.id * 10 + staff[0].get().id;          // 100 + 2
}
static_assert(referenceWrapperDemo() == 102);
constexpr const Teacher* danglingPart()
{
    Teacher local{ 3 };
    return &local;                                 // the part dies here
}
// static_assert(danglingPart()->id == 3);         // ERROR: accessing 'local' outside its lifetime (dangling aggregation)
// constexpr int pointAtLocal() { Teacher local{ 4 }; constexpr Department dept{ &local }; return dept.teacherId(); }   // ERROR: the address of a local is not a constant expression
int main()
{
    std::cout << "department teacher : " << g_dept.teacherId() << '\n';
    std::cout << "club leader        : " << g_club.leaderId() << '\n';
    std::cout << "shared part        : " << sharedPart() << '\n';
    std::cout << "reference_wrapper  : " << referenceWrapperDemo() << '\n';
    return 0;
}
