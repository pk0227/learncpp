// 14_3_Const_class_objects_n_const_member_functions/22_const_member_disables_assignment_and_move.cpp
// Demonstrates the hidden costs of const member variables.
//
// 1. Copy CONSTRUCTION still works (it initializes a new const member, which is allowed).
// 2. Copy ASSIGNMENT and move ASSIGNMENT are implicitly DELETED (the const member cannot be
//    assigned). So the type cannot be reassigned, swapped with std::swap, sorted, or erased
//    from the middle of a std::vector (those all assign elements).
//    push_back / emplace_back still work: they construct, they do not assign.
// 3. Move CONSTRUCTION silently COPIES the const member: std::move on a const member gives a
//    const T&&, which cannot bind to T&&, so the copy constructor is chosen. For a
//    const std::string that means a full string copy where a cheap move was expected.
// (Chapter 21 shows how to write operator= by hand for the non-const members.)
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

struct Employee
{
    const std::string name;
    int salary{};
};

int main()
{
    Employee a{ "Alice", 100 };
    Employee b{ a };                       // OK: copy construction
    std::cout << "copy: " << b.name << '\n';

    // b = a;                              // ERROR: use of deleted function 'Employee& Employee::operator=(const Employee&)'
    // b = Employee{ "Bob", 50 };          // ERROR: move assignment is deleted too
    // std::swap(a, b);                    // ERROR: swap needs move assignment

    std::vector<Employee> staff{};
    staff.push_back({ "Carol", 300 });     // OK: constructs in place
    staff.emplace_back(Employee{ "Dave", 200 });
    // staff.erase(staff.begin());         // ERROR: erase shifts elements with assignment
    // std::sort(staff.begin(), staff.end(),
    //           [](const Employee& l, const Employee& r) { return l.salary < r.salary; }); // ERROR

    Employee source{ "A long name that will not fit into the small string buffer", 1 };
    Employee moved{ std::move(source) };   // "move" construction...
    std::cout << "source.name after move: \"" << source.name << "\"\n";  // ...still full: it was COPIED
    std::cout << "moved.name: \"" << moved.name << "\"\n";
    return 0;
}
