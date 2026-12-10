// 14_3_Const_class_objects_n_const_member_functions/25_const_in_signature_override_and_ref_qualifiers.cpp
// Demonstrates how the trailing const of a member function interacts with virtual, override,
// ref-qualifiers, noexcept and static (see Declaration_Keywords_Cheat_Sheet.md, Section 5.6).
//
// - The trailing const is part of the member function's signature. So for virtual functions:
//     Base:    virtual int area() const;
//     Derived: int area();          -> does NOT override; it HIDES Base::area. A call through a
//                                     Base& still runs Base::area (silent bug). GCC 14 warns with -Wall
//                                     ("was hidden", -Woverloaded-virtual); g++ 11 only with
//                                     -Woverloaded-virtual. That warning is expected in this file.
//     Derived: int area() override; -> compile error "marked 'override', but does not override".
//   Always write override, and match const exactly. (Virtual functions: Chapter 25.)
// - const and ref-qualifiers combine. Which objects can call each form:
//     f() const      -> any object: const or non-const, lvalue or rvalue
//     f() const &    -> also any object (a const & binds rvalues too) unless an && overload exists
//     f() &          -> non-const lvalues only (not temporaries, not const objects)
//     f() &&         -> rvalues only (temporaries, std::move(x))
//     f() const &&   -> const rvalues (rare; e.g. to "= delete" calls on const temporaries)
//   (Ref-qualifiers in depth: Chapter 15, Section 10.)
// - const and noexcept are independent: const says "does not modify the object", noexcept says
//   "does not throw". A getter is often both: int size() const noexcept.
// - const and static never combine (no this). const and constexpr combine and are independent (C++14+).
#include <iostream>
#include <string>
#include <utility>
class Shape
{
public:
    virtual int area() const { return 0; }
    virtual ~Shape() = default;
};
class GoodSquare : public Shape
{
public:
    int area() const override { return 4; }        // const matches: overrides
};
class BuggySquare : public Shape
{
public:
    int area() { return 9; }                       // missing const: hides, does not override
};
class Name
{
public:
    explicit Name(std::string s) : m_s{ std::move(s) } {}
    const std::string& get() const & { return m_s; }   // lvalues: return a reference
    std::string get() && { return std::move(m_s); }    // temporaries: move the string out
    std::size_t size() const noexcept { return m_s.size(); }   // const AND noexcept
private:
    std::string m_s;
};
class Handle
{
public:
    int use() & { return 1; }                      // non-const lvalues only
    void use() const && = delete;                  // forbid calls on const temporaries
};
// class OverrideCheck : public Shape { public: int area() override { return 9; } };   // ERROR: marked override, but does not override (const missing)
// int lvalueOnly() { Handle{}.use(); return 0; }                                      // ERROR: use of deleted function (a temporary picks the deleted const && overload)
int main()
{
    GoodSquare good{};
    BuggySquare buggy{};
    const Shape& g{ good };
    const Shape& b{ buggy };
    std::cout << "GoodSquare via Shape& : " << g.area() << '\n';     // 4
    std::cout << "BuggySquare via Shape&: " << b.area() << '\n';     // 0 (Base version!)
    std::cout << "BuggySquare directly  : " << buggy.area() << '\n'; // 9
    Name n{ "Alice" };
    const std::string& ref{ n.get() };             // const & overload: no copy
    std::string moved{ Name{ "Bob" }.get() };      // && overload: string moved out of the temporary
    std::cout << "lvalue get: " << ref << ", rvalue get: " << moved << ", size: " << n.size() << '\n';
    Handle h{};
    std::cout << "Handle lvalue use: " << h.use() << '\n';
    return 0;
}
