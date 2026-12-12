// 14_2_Member functions/7_member_function_keywords_overview.cpp
// One class showing every declaration keyword a member function can carry, with a short check of
// what each one changes (see Declaration_Keywords_Cheat_Sheet.md, Section 5.6 and 5.7).
//
// Keyword (where it is covered in depth)        What it changes
//   inline (this section)                       ODR: may be defined in several files; implicit for in-class definitions
//   const / volatile (Section 3)                type of this: callable on const / volatile objects
//   & / && ref-qualifiers (Chapter 15)          callable only on lvalue / rvalue objects
//   static (Chapter 15)                         no this: called as Class::f(), cannot touch non-static members
//   constexpr / consteval (Section 15, F)       may / must run at compile time; constexpr is NOT implicitly const (C++14+)
//   noexcept (Chapter 27)                       promises not to throw; checked with noexcept(expr)
//   virtual / override / final / = 0 (Ch. 25)   dynamic dispatch through the vtable
//   explicit (Chapter 21)                       conversion operators only: no implicit conversion
//   = default / = delete (Sections 9, 12)       compiler-generated / forbidden function
//   friend (Chapter 15)                         a non-member (or another class's member) gets access
//   [[nodiscard]], [[deprecated]] (attributes)  warnings when the result is ignored / when it is used
//   explicit object parameter (C++23, Ch. 15)   void f(this const S& self): "deducing this"
//   static operator() / operator[] (C++23)      call/subscript operator without an object
// Not allowed on member functions: mutable, thread_local, extern, constinit, register.
#include <iostream>
#include <type_traits>
#include <utility>
class Shape                                                // virtual functions live in a polymorphic base
{
public:
    virtual int kind() const { return 0; }                 // dynamic dispatch
    virtual int area() const = 0;                          // pure virtual: Shape is abstract
    virtual ~Shape() = default;                            // defaulted (and virtual)
};
class Square final : public Shape                          // final class: no further derivation
{
public:
    int kind() const override { return 1; }                // override: checked by the compiler
    int area() const final { return 4; }                   // final function: cannot be overridden again
};
class Widget                                               // non-polymorphic, so it can be constexpr on g++ 11 too
{
public:
    constexpr explicit Widget(int v) : m_value{ v } {}
    int get() const { return m_value; }                    // const: callable on const objects
    void set(int v) { m_value = v; }                       // non-const: needs a modifiable object
    int volatileRead() const volatile { return m_value; }  // callable on volatile objects too
    int category() & { return 1; }                         // lvalue objects only
    int category() && { return 2; }                        // rvalue (temporary) objects only
    static int instances() { return s_instances; }         // no this
    constexpr int twice() const { return 2 * m_value; }    // compile-time capable
    consteval static int unitSize() { return 4; }          // compile-time only
    int safe() const noexcept { return m_value; }          // non-throwing
    Widget(const Widget&) = default;                       // defaulted copy constructor
    explicit operator bool() const { return m_value != 0; }   // explicit conversion operator
    [[nodiscard]] int compute() const { return m_value * 3; } // warns if the result is ignored
    [[deprecated("use get()")]] int value() const { return m_value; }
    void forbidden(double) = delete;                       // calling it with a double is an error
    void forbidden(int) {}
    friend int peek(const Widget& w) { return w.m_value; } // hidden friend (a non-member)
#if defined(__cpp_explicit_this_parameter)
    int viaSelf(this const Widget& self) { return self.m_value; }   // C++23 deducing this
#endif
private:
    int m_value{};
    static inline int s_instances{ 0 };
};
#if defined(__cpp_static_call_operator)
struct Adder { static int operator()(int a, int b) { return a + b; } };   // C++23 static operator()
#endif
static_assert(Widget{ 4 }.twice() == 8);                   // constexpr member on a constexpr temporary
static_assert(Widget::unitSize() == 4);
static_assert(noexcept(std::declval<const Widget&>().safe()));
static_assert(!noexcept(std::declval<const Widget&>().get()));
static_assert(!std::is_convertible_v<Widget, bool>);       // explicit operator bool: no implicit conversion
static_assert(std::is_polymorphic_v<Shape> && std::is_abstract_v<Shape> && std::is_final_v<Square>);
// struct BadMutable { mutable int bad() const; };          // ERROR: mutable cannot apply to a function
// struct BadStatic { static int f() const; };              // ERROR: static member function cannot have cv-qualifier
// bool b = Widget{ 1 };                                   // ERROR: explicit conversion operator blocks implicit bool
// int callDeleted() { Widget w{ 1 }; w.forbidden(1.5); return 0; }   // ERROR: use of deleted function
// int lvalueOnRvalue() { Widget w{ 1 }; return std::move(w).category() + Widget{ 2 }.get() + w.category() + std::as_const(w).category(); }   // ERROR: const lvalue has no matching & / && overload
int main()
{
    Widget w{ 5 };
    const Widget cw{ 6 };
    volatile Widget vw{ 7 };
    Square sq{};
    const Shape& base{ sq };
    std::cout << "const call        : " << cw.get() << '\n';
    std::cout << "volatile call     : " << vw.volatileRead() << '\n';
    std::cout << "& vs && overload  : " << w.category() << ' ' << Widget{ 1 }.category() << '\n';
    std::cout << "static call       : " << Widget::instances() << '\n';
    std::cout << "virtual dispatch  : " << base.kind() << '\n';
    std::cout << "explicit bool     : " << static_cast<bool>(w) << '\n';
    std::cout << "nodiscard used    : " << w.compute() << '\n';
    std::cout << "hidden friend     : " << peek(w) << '\n';
#if defined(__cpp_explicit_this_parameter)
    std::cout << "deducing this     : " << w.viaSelf() << '\n';
#endif
#if defined(__cpp_static_call_operator)
    std::cout << "static operator() : " << Adder::operator()(2, 3) << '\n';
#endif
    w.set(9);
    std::cout << "after set         : " << w.get() << '\n';
    return 0;
}
