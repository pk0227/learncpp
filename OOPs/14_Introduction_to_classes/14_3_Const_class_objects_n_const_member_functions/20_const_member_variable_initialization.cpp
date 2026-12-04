// 14_3_Const_class_objects_n_const_member_functions/20_const_member_variable_initialization.cpp
// Demonstrates const member variables (const non-static data members): how they are initialized
// and what can never be done to them afterwards.
//
// - A const member is a PER-OBJECT constant: each object can hold a different value,
//   fixed once at construction and never changed for the lifetime of that object.
// - It must be INITIALIZED, either by a default member initializer or by the member
//   initializer list. Assigning it in the constructor body is an error: by the time the body
//   runs, the member is already initialized, so "=" there is assignment, not initialization.
// - If both exist, the member initializer list wins over the default member initializer.
// - A const member stays const even inside a NON-const object and NON-const member functions.
// - Only static members may be constexpr. A non-static constexpr member is an error.
#include <iostream>
#include <string>
#include <string_view>

class Account
{
    const int m_id;                         // must be set by every constructor
    const std::string m_currency{ "USD" };  // default member initializer
    double m_balance{};                     // ordinary, changeable member

public:
    Account(int id) : m_id{ id } {}                                         // m_currency = "USD"
    Account(int id, std::string_view cur) : m_id{ id }, m_currency{ cur } {} // initializer list wins

    // Account(int id, double b)
    // {
    //     m_id = id;                       // ERROR: assignment of read-only member 'Account::m_id'
    //     m_balance = b;                   // (and m_id was never initialized)
    // }

    void deposit(double amount)             // non-const member function...
    {
        m_balance += amount;                // OK: ordinary member
        // m_id = 0;                        // ERROR: ...still cannot modify a const member
    }

    void print() const
    {
        std::cout << "id " << m_id << ", " << m_balance << ' ' << m_currency << '\n';
    }
};

struct Bad
{
    // constexpr int limit{ 10 };           // ERROR: non-static data member cannot be constexpr
    static constexpr int limit{ 10 };       // OK: class-wide constant (see Chapter 15, static members)
};

int main()
{
    Account a{ 1 };
    Account b{ 2, "EUR" };                  // each object has its own const values

    a.deposit(50.0);                        // a is NOT const, yet a.m_id still cannot change
    a.print();                              // id 1, 50 USD
    b.print();                              // id 2, 0 EUR

    // UB: even in a non-const object, a const member was CREATED const, so casting const away
    // and writing to it is undefined behavior:
    // const_cast<int&>(a.m_id) = 99;       // (also private here; the rule holds for public members too)

    std::cout << "Bad::limit = " << Bad::limit << '\n';
    return 0;
}
