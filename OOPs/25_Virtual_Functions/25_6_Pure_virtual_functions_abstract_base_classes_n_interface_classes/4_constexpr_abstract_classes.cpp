// 25_6_Pure_virtual_functions_abstract_base_classes_n_interface_classes/4_constexpr_abstract_classes.cpp
// Demonstrates abstract base classes and interface classes used at compile time (C++20).
//
// - A pure virtual function can be declared constexpr: constexpr virtual int area() const = 0;
//   The class stays abstract (no objects of it), and the derived overrides are called at compile time.
// - An interface class (only pure virtual functions + virtual destructor) works the same way, so code
//   written against an interface can run inside static_assert.
// - Calling a pure virtual function from the base constructor or destructor is undefined behavior at
//   runtime (usually "pure virtual method called" and abort). In a constant expression it is a compile
//   error (GCC says "used before its definition" for the pure function). GCC also warns when it compiles
//   the Widget constructor below ("pure virtual ... called from constructor"); that warning is expected.
// - A pure virtual function with a definition (Base::f() = 0 plus a body) can be constexpr too. The
//   derived class calls it with Base::f(). The body must be defined outside the class, as usual.
// - Same g++ 11 workaround as in 25_2/3_constexpr_virtual_functions.cpp: derived classes declare
//   "constexpr ~X() override {}" because the base destructor is virtual.
#include <iostream>
class IShape                                       // interface class
{
public:
    constexpr virtual ~IShape() = default;
    constexpr virtual int area() const = 0;        // constexpr pure virtual
    constexpr virtual int corners() const = 0;
};
class Triangle : public IShape
{
public:
    constexpr Triangle(int base, int height) : m_b{ base }, m_h{ height } {}
    constexpr ~Triangle() override {}
    constexpr int area() const override { return m_b * m_h / 2; }
    constexpr int corners() const override { return 3; }
private:
    int m_b{};
    int m_h{};
};
class Box : public IShape
{
public:
    constexpr explicit Box(int side) : m_side{ side } {}
    constexpr ~Box() override {}
    constexpr int area() const override { return m_side * m_side; }
    constexpr int corners() const override { return 4; }
private:
    int m_side{};
};
constexpr int describe(const IShape& s) { return s.corners() * 100 + s.area(); }   // uses only the interface
static_assert(describe(Triangle{ 4, 3 }) == 306);
static_assert(describe(Box{ 5 }) == 425);
constexpr int totalCorners()
{
    IShape* shapes[]{ new Triangle{ 2, 2 }, new Box{ 1 }, new Box{ 2 } };   // owned through the interface
    int sum{ 0 };
    for (IShape* s : shapes)
        sum += s->corners();
    for (IShape* s : shapes)
        delete s;                                  // virtual destructor: frees each derived object
    return sum;                                    // 3 + 4 + 4
}
static_assert(totalCorners() == 11);
class Animal                                       // pure virtual WITH a definition
{
public:
    constexpr virtual ~Animal() = default;
    constexpr virtual int legs() const = 0;
};
constexpr int Animal::legs() const { return 4; }   // default implementation, defined out of class
class Dog : public Animal
{
public:
    constexpr ~Dog() override {}
    constexpr int legs() const override { return Animal::legs(); }   // reuse the base body explicitly
};
class Bird : public Animal
{
public:
    constexpr ~Bird() override {}
    constexpr int legs() const override { return 2; }
};
static_assert(Dog{}.legs() == 4);
static_assert(Bird{}.legs() == 2);
class Widget                                       // calls a pure virtual from its constructor
{
public:
    constexpr Widget() { m_size = size(); }        // UB: the derived part does not exist yet
    constexpr virtual ~Widget() = default;
    constexpr virtual int size() const = 0;
private:
    int m_size{};
};
class Button : public Widget
{
public:
    constexpr ~Button() override {}
    constexpr int size() const override { return 1; }
};
// static_assert((Button{}, true));                // ERROR: pure virtual called from the base constructor
// static_assert(IShape{}.area() == 0);            // ERROR: cannot create an object of abstract class type
int main()
{
    constexpr int t{ describe(Triangle{ 4, 3 }) }; // computed by the compiler
    constexpr int c{ totalCorners() };
    std::cout << "describe(Triangle{4,3}) : " << t << '\n';
    std::cout << "total corners           : " << c << '\n';
    std::cout << "Dog legs / Bird legs    : " << Dog{}.legs() << " / " << Bird{}.legs() << '\n';
    return 0;
}
