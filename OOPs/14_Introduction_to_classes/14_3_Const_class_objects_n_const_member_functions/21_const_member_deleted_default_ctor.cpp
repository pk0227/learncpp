// 14_3_Const_class_objects_n_const_member_functions/21_const_member_deleted_default_ctor.cpp
// Demonstrates how a const member variable affects the implicit default constructor and aggregates.
//
// - If a const member has NO default member initializer (and is not of a class type with a
//   user-provided default constructor), the implicit default constructor is DELETED:
//   it would leave the const member uninitialized forever.
// - Giving the const member a default member initializer (or writing a constructor that
//   initializes it) brings default construction back.
// - Aggregates may have const members. Aggregate initialization works, including {} which
//   value-initializes the const member to 0. Plain "S s;" does not.
#include <iostream>

class NoInit
{
    const int m_value;                 // no default member initializer (g++ -Wall warns about this on purpose)

public:
    int get() const { return m_value; }
    // NoInit() = default here would also be defined as deleted
};

class WithInit
{
    const int m_value{ 7 };            // default member initializer

public:
    int get() const { return m_value; }
};

struct Point                           // aggregate with const members
{
    const int x;
    const int y;
};

int main()
{
    // NoInit n;                       // ERROR: use of deleted function 'NoInit::NoInit()'
    // NoInit n{};                     // ERROR: same (NoInit is not an aggregate: private member)
    WithInit w;                        // OK
    std::cout << w.get() << '\n';      // 7

    Point p{ 1, 2 };                   // OK: aggregate initialization
    Point origin{};                    // OK: x and y value-initialized to 0
    // Point q;                        // ERROR: use of deleted function 'Point::Point()'
    // p.x = 5;                        // ERROR: assignment of read-only member 'Point::x'

    std::cout << p.x << ',' << p.y << "  " << origin.x << ',' << origin.y << '\n';
    return 0;
}
