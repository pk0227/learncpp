// 14_2_Member functions/8_out_of_class_definition_keyword_rules.cpp
// Demonstrates which declaration keywords go on the in-class declaration only, which must be
// repeated on an out-of-class definition, and which may appear on either.
//
// - In-class declaration ONLY (repeating them on the definition is an error):
//     static, virtual, override, final, explicit, friend, default arguments, = 0
// - Must appear on BOTH (they are part of the function's type or signature, or must match):
//     const, volatile, & / && (otherwise "no declaration matches"),
//     noexcept ("different exception specifier"),
//     constexpr / consteval ("differs in 'constexpr'": all declarations must agree)
// - Either place: inline (the function is inline if any declaration says inline; use it on the
//   definition when the definition is in a header), attributes like [[nodiscard]] (put them on the
//   in-class declaration so every caller sees them).
// - = default may be written on an out-of-class definition (then the function is "user-provided").
//   = delete must be on the FIRST declaration. g++ 11 silently accepts a later "= delete";
//   GCC 14 warns ("deleted definition ... is not first declaration").
// - A pure virtual function may still get a definition outside the class (without "= 0").
#include <iostream>
class Account
{
public:
    explicit Account(int balance);                  // explicit: here only
    static int count();                             // static: here only
    virtual int fee() const;                        // virtual: here only; const: here AND on the definition
    void deposit(int amount, int times = 1);        // default argument: here only
    int balance() const noexcept;                   // const + noexcept: both places
    constexpr int bonus() const;                    // constexpr: both places
    [[nodiscard]] int interest() const;             // attribute on the declaration that callers see
    int tax() const;                                // inline added on the definition below
    virtual ~Account() = default;
private:
    int m_balance{};
    static inline int s_count{ 0 };
};
Account::Account(int balance) : m_balance{ balance } { ++s_count; }   // no "explicit"
int Account::count() { return s_count; }           // no "static"
int Account::fee() const { return 1; }             // no "virtual", but "const" repeated
void Account::deposit(int amount, int times) { m_balance += amount * times; }   // no default argument
int Account::balance() const noexcept { return m_balance; }
constexpr int Account::bonus() const { return 5; }
int Account::interest() const { return m_balance / 10; }
inline int Account::tax() const { return m_balance / 5; }   // inline: needed if this definition is in a header
class Savings : public Account
{
public:
    using Account::Account;
    int fee() const override;                       // override: here only
};
int Savings::fee() const { return 0; }             // no "override"
struct Interface
{
    virtual int id() const = 0;                     // pure virtual ...
    virtual ~Interface() = default;
};
int Interface::id() const { return -1; }           // ... may still have a definition (no "= 0" here)
struct Impl : Interface
{
    int id() const override { return Interface::id() + 2; }   // calls the base definition
};
// struct E1 { static int f(); };            static int E1::f() { return 0; }            // ERROR: cannot declare member function to have static linkage
// struct E2 { virtual int f() const; };     virtual int E2::f() const { return 1; }     // ERROR: 'virtual' outside class declaration
// struct E3 : Account { using Account::Account; int fee() const override; }; int E3::fee() const override { return 0; }   // ERROR: virt-specifiers not allowed outside a class definition
// struct E4 { explicit E4(int); };          explicit E4::E4(int) {}                     // ERROR: 'explicit' outside class declaration
// struct E5 { void f(int x = 1); };         void E5::f(int x = 1) { (void)x; }          // ERROR: default argument given again
// struct E6 { int f() const; };             int E6::f() { return 0; }                   // ERROR: no declaration matches (const missing)
// struct E7 { int f() noexcept; };          int E7::f() { return 0; }                   // ERROR: different exception specifier (noexcept missing)
// struct E8 { constexpr int f() const; };   int E8::f() const { return 5; }             // ERROR: redeclaration differs in 'constexpr'
// struct E9 { virtual int f() const = 0; }; int E9::f() const = 0;                       // ERROR: '= 0' only on the in-class declaration
int main()
{
    Account a{ 100 };
    a.deposit(10);                                  // default argument taken from the declaration
    Savings s{ 50 };
    const Account& base{ s };
    Impl impl{};
    std::cout << "balance  : " << a.balance() << '\n';
    std::cout << "count    : " << Account::count() << '\n';
    std::cout << "fee      : " << a.fee() << " / savings via base: " << base.fee() << '\n';
    std::cout << "interest : " << a.interest() << ", tax: " << a.tax() << ", bonus: " << a.bonus() << '\n';
    std::cout << "pure virtual with a body: " << impl.id() << '\n';
    return 0;
}
