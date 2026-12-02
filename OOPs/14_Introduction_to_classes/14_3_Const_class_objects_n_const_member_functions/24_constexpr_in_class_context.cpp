// 14_3_Const_class_objects_n_const_member_functions/24_constexpr_in_class_context.cpp
// Demonstrates every const / constexpr / consteval / constinit qualifier a class can use, side by side.
// Each line points to the chapter that covers it in depth.
//
//   const int m_id;                  per-object constant (this section)
//   constexpr int m_x;               ERROR: only STATIC data members can be constexpr (this section)
//   static const int s_a{ 1 };       class-wide constant; in-class init only for integral/enum (Chapter 15)
//   static constexpr double s_b;     class-wide compile-time constant of ANY literal type (Chapter 15)
//   static constinit inline int s_c; class-wide, initialized at compile-time, but mutable (F_Constexpr_functions)
//   constexpr Account(...)           constexpr constructor: makes the class a literal type (Chapter 14 Section 15)
//   int get() const                  const member function: callable on const objects (this section)
//   constexpr int get() const        constexpr AND const: callable on constexpr objects at compile-time
//   constexpr void set(int)          constexpr but NOT const (C++14+): usable on non-const objects,
//                                    including objects created during constant evaluation
//   consteval Account(...)           compile-time-only constructor (Chapter 14 Section 15)
//   constexpr Account a{...};        constexpr object: implicitly const, so only const members are callable
#include <iostream>

class Account
{
    const int m_id;                                   // per-object constant
    int m_balance{};
    // constexpr int m_limit{ 10 };                   // ERROR: non-static data member 'm_limit' declared 'constexpr'

public:
    static const int s_version{ 2 };                  // integral: const is enough for in-class init
    static constexpr double s_rate{ 0.05 };           // non-integral: constexpr required
    static constinit inline int s_created{ 0 };       // C++20: compile-time init, still mutable

    constexpr Account(int id, int balance) : m_id{ id }, m_balance{ balance } {}

    constexpr int id() const { return m_id; }         // const + constexpr
    constexpr int balance() const { return m_balance; }
    constexpr void deposit(int amount) { m_balance += amount; }   // constexpr, NOT const
};

constexpr int balanceAfterDeposit()
{
    Account temp{ 1, 100 };     // non-const object created during constant evaluation
    temp.deposit(50);           // non-const constexpr member function: fine here
    return temp.balance();
}

int main()
{
    constexpr Account fixed{ 7, 500 };                // constexpr object: implicitly const
    static_assert(fixed.id() == 7 && fixed.balance() == 500);
    // fixed.deposit(1);                              // ERROR: passing 'const Account' as 'this' argument discards qualifiers
    static_assert(balanceAfterDeposit() == 150);
    static_assert(Account::s_version == 2 && Account::s_rate == 0.05);

    Account runtime{ 8, 10 };                         // ordinary object: everything callable
    runtime.deposit(5);
    ++Account::s_created;

    std::cout << fixed.balance() << ' ' << runtime.balance() << ' ' << Account::s_created << '\n';
    return 0;
}
