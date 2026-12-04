// 14_3_Const_class_objects_n_const_member_functions/23_const_member_alternatives.cpp
// Demonstrates the recommended alternatives to const member variables, and the difference
// between a const pointer member and a pointer-to-const member.
//
// C++ Core Guidelines C.12: "Don't make data members const or references in a copyable or
// movable type." Instead:
//   1. Make the member PRIVATE and NON-const, and provide only a getter (no setter).
//      Callers cannot change it, but the class stays assignable, swappable, sortable, movable.
//   2. For a value that is the same for EVERY object, use static constexpr (class-wide constant).
//
// Pointer members, two different "const"s:
//   int* const p   -> the MEMBER is const: p cannot be re-pointed, *p can change.
//                     Makes the class non-assignable, like any const member.
//   const int* p   -> the POINTEE is const: *p cannot change through p, p can be re-pointed.
//                     The member itself is not const, so the class stays assignable.
#include <algorithm>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class Employee
{
    std::string m_name{};                    // private, non-const: immutable to callers
    int m_salary{};

public:
    static constexpr int maxSalary{ 1'000 }; // same value for every Employee

    Employee(std::string_view name, int salary) : m_name{ name }, m_salary{ salary } {}

    const std::string& name() const { return m_name; }   // getter only, no setName()
    int salary() const { return m_salary; }
};

struct ConstPtrMember   { int* const p; };   // member const   -> not assignable
struct PtrToConstMember { const int* p; };   // pointee const  -> still assignable

int main()
{
    std::vector<Employee> staff{ { "Carol", 300 }, { "Alice", 100 }, { "Bob", 200 } };
    std::sort(staff.begin(), staff.end(),    // works: Employee is assignable
              [](const Employee& l, const Employee& r) { return l.salary() < r.salary(); });
    staff.erase(staff.begin());              // works
    std::swap(staff[0], staff[1]);           // works
    for (const auto& e : staff)
        std::cout << e.name() << ' ' << e.salary() << '\n';
    // staff[0].m_name = "X";                // ERROR: private, and there is no setter
    std::cout << "max: " << Employee::maxSalary << '\n';

    int x{ 1 };
    int y{ 2 };

    ConstPtrMember c1{ &x };
    *c1.p = 10;                              // OK: pointee is writable
    // c1.p = &y;                            // ERROR: the member pointer is const
    // c1 = ConstPtrMember{ &y };            // ERROR: copy assignment is deleted

    PtrToConstMember c2{ &x };
    // *c2.p = 20;                           // ERROR: pointee is const through p
    c2.p = &y;                               // OK: the member itself can be re-pointed
    c2 = PtrToConstMember{ &x };             // OK: class stays assignable

    std::cout << x << ' ' << *c2.p << '\n';  // 10 10
    return 0;
}
