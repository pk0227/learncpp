// 24_4_Calling_inherited_functions_n_overriding_behavior/8_constexpr_name_hiding_and_base_calls.cpp
// Proves the name lookup and overload rules of derived classes at compile time with static_assert.
//
// - Name lookup, name hiding and overload resolution all happen at compile time anyway, so constexpr
//   functions that return "which function ran" let static_assert document the rules:
//     * a derived function with the same NAME hides ALL base overloads (d.print(5) -> Derived::print(double))
//     * "using Base::print;" brings the base overloads back (d.print(5) -> Base::print(int))
//     * Base::print(...) calls the base version explicitly (no recursion)
//     * a friend of the base is reached by upcasting: static_cast<const Base&>(d)
// - "= delete" on a derived function (Section 8, hiding functionality) is rejected at compile time, even
//   inside a constexpr function that is never called. The base version is still reachable through
//   Base:: or a Base&.
// - Access changes with using-declarations (making a base member private in Derived) are also checked
//   at compile time, but they do not stop access through a Base&: the same "subvert by casting" rule.
#include <iostream>
class Base
{
public:
    constexpr int print(int) const { return 1; }
    constexpr int print(double) const { return 2; }
    constexpr int value() const { return 10; }
    friend constexpr int describe(const Base&) { return 100; }   // friend: not a member of Base
};
class Hiding : public Base
{
public:
    constexpr int print(double) const { return 3; }   // hides BOTH Base::print overloads
};
class Unhiding : public Base
{
public:
    using Base::print;                                 // Base::print(int) and (double) visible again
    constexpr int print(double) const { return 3; }    // this one wins over Base::print(double)
};
class Extending : public Base
{
public:
    constexpr int value() const { return Base::value() + 1; }   // calls the base version, no recursion
    friend constexpr int describe(const Extending& e)
    {
        return describe(static_cast<const Base&>(e)) + 1;       // upcast to reach Base's friend
    }
};
class Restricted : public Base
{
public:
    int value() const = delete;                        // hidden + deleted in Derived only
private:
    using Base::print;                                 // public in Base, private in Restricted
};
static_assert(Hiding{}.print(5) == 3);                 // 5 converted to double: Base::print(int) is hidden
static_assert(Hiding{}.Base::print(5) == 1);           // qualified name finds the base overload
static_assert(Unhiding{}.print(5) == 1);               // normal overload resolution across both scopes
static_assert(Unhiding{}.print(5.0) == 3);
static_assert(Extending{}.value() == 11);
static_assert(describe(Extending{}) == 101);
static_assert(Restricted{}.Base::value() == 10);       // base version still reachable
constexpr int throughBase(const Base& b) { return b.value() + b.print(1); }
static_assert(throughBase(Restricted{}) == 11);        // a Base& subverts Restricted's hiding
// static_assert(Restricted{}.value() == 10);          // ERROR: use of deleted function Restricted::value
// static_assert(Restricted{}.print(1) == 1);          // ERROR: print is private within Restricted
int main()
{
    std::cout << "Hiding{}.print(5)      : " << Hiding{}.print(5) << " (Derived::print(double))\n";
    std::cout << "Unhiding{}.print(5)    : " << Unhiding{}.print(5) << " (Base::print(int))\n";
    std::cout << "Extending{}.value()    : " << Extending{}.value() << '\n';
    std::cout << "describe(Extending{})  : " << describe(Extending{}) << '\n';
    return 0;
}
