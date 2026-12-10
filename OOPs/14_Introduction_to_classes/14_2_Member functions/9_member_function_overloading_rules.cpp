// 14_2_Member functions/9_member_function_overloading_rules.cpp
// Demonstrates what member functions can and cannot be overloaded on.
//
// CAN overload on (besides the parameter list):
//   - const / volatile of the implicit object: int get();  int get() const;   (Section 3)
//   - ref-qualifier: int get() &;  int get() &&;  int get() const &;          (Chapter 15)
//     Rule: if one overload of a name with the same parameters has a ref-qualifier, all must have one.
// CANNOT overload on:
//   - return type alone:  int f();  double f();               -> "cannot be overloaded"
//   - static vs non-static with the same parameters:          -> "cannot be overloaded"
//   - noexcept alone (it is part of the type, but not of the overload signature)
// A static and a non-static member with DIFFERENT parameters are fine.
// Which overload is picked:
//   non-const lvalue -> get() (& if present); const lvalue -> get() const (const &); rvalue -> get() && if
//   present, otherwise a const & or unqualified overload (a temporary can call a non-const member function).
#include <iostream>
#include <utility>
class Box
{
public:
    int get() & { return 1; }                      // non-const lvalue
    int get() const & { return 2; }                // const lvalue (also binds rvalues if no && overload)
    int get() && { return 3; }                     // rvalue (temporary or std::move)
    void log(int) {}                               // non-static ...
    static void log() {}                           // ... and static with different parameters: OK
    int value() { return 10; }                     // const overload pair
    int value() const { return 20; }
};
class Plain
{
public:
    int read() const { return 7; }                 // no ref-qualifier: callable on rvalues too
    int touch() { return 8; }                      // non-const: still callable on a temporary
};
// struct R1 { int f(); double f(); };            // ERROR: cannot be overloaded (return type only)
// struct R2 { void f(); static void f(); };      // ERROR: static and non-static with the same parameters
// struct R3 { void f() &; void f(); };           // ERROR: mixing ref-qualified and unqualified overloads
// struct R4 { void f() noexcept; void f(); };    // ERROR: noexcept alone does not overload
int main()
{
    Box b{};
    const Box cb{};
    std::cout << "lvalue get()        : " << b.get() << '\n';            // 1
    std::cout << "const lvalue get()  : " << cb.get() << '\n';           // 2
    std::cout << "rvalue get()        : " << Box{}.get() << '\n';        // 3
    std::cout << "std::move(b).get()  : " << std::move(b).get() << '\n'; // 3
    std::cout << "value() / const     : " << b.value() << " / " << std::as_const(b).value() << '\n';
    std::cout << "temporary non-const : " << Plain{}.touch() << ", const read: " << Plain{}.read() << '\n';
    Box::log();
    b.log(1);
    return 0;
}
