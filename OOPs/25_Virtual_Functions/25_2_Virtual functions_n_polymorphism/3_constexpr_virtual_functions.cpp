// 25_2_Virtual functions_n_polymorphism/3_constexpr_virtual_functions.cpp
// Demonstrates constexpr virtual functions (C++20): virtual dispatch during constant evaluation.
//
// - Before C++20 a virtual function could not be constexpr. GCC accepts it in -std=c++17 as a silent
//   extension; with -pedantic-errors it reports "member 'f' can be declared both 'virtual' and
//   'constexpr' only in -std=c++20". So use -pedantic-errors when you need strict standard checks.
//   C++20 (P1064) allows it, and a virtual call made during constant evaluation dispatches to the
//   DYNAMIC type of the object, exactly like at runtime. The compiler knows every object's real type
//   during constant evaluation, so it simply calls the final overrider.
// - Mixing is allowed: a constexpr function may override a non-constexpr one and vice versa. But the
//   function that is actually called at compile time must be constexpr ("call to non-constexpr function").
// - consteval and virtual (C++20): a consteval function may only override / be overridden by another
//   consteval function. consteval and non-consteval virtual functions cannot be mixed in one hierarchy.
// - A class with virtual functions can still be a literal type, so constexpr objects of it can exist.
//   They have a vptr like any other object (stored in read-only data at runtime).
// - The usual runtime rules still hold at compile time, and static_assert proves them:
//     * virtual calls from a base constructor go to the BASE version (derived part not built yet),
//     * default arguments come from the STATIC type, the body from the DYNAMIC type,
//     * a sliced copy (Base b = derived) calls the Base version.
// - Virtual destructors and delete through a base pointer at compile time:
//   25_4_.../3_constexpr_virtual_destructor.cpp. dynamic_cast and typeid: 25_9_Dynamic_casting/3_*.cpp.
// - g++ 11 bug: if the base has a virtual destructor, the derived class's implicit destructor is rejected
//   in constant evaluation ("virtual constexpr Square::~Square() used before its definition").
//   Workaround used below: give each derived class a user-provided "constexpr ~X() override {}".
//   GCC 14 does not need it (the fix version between 11 and 14 was not tested).
#include <array>
#include <iostream>
class Shape
{
public:
    constexpr Shape() : m_builtAs{ kind() } {}     // virtual call from a constructor
    constexpr virtual ~Shape() = default;          // C++20: constexpr virtual destructor
    constexpr virtual int area() const { return 0; }
    constexpr virtual int kind() const { return 0; }
    constexpr virtual int scaled(int factor = 10) const { return area() * factor; }
    constexpr int builtAs() const { return m_builtAs; }
private:
    int m_builtAs{};
};
class Square : public Shape
{
public:
    constexpr explicit Square(int side) : m_side{ side } {}
    constexpr ~Square() override {}               // g++ 11 workaround (see header)
    constexpr int area() const override { return m_side * m_side; }
    constexpr int kind() const override { return 1; }
    constexpr int scaled(int factor = 100) const override { return area() * factor; }   // trap: different default
private:
    int m_side{};
};
class Rect final : public Shape
{
public:
    constexpr Rect(int w, int h) : m_w{ w }, m_h{ h } {}
    constexpr ~Rect() override {}
    constexpr int area() const override { return m_w * m_h; }
    constexpr int kind() const override { return 2; }
private:
    int m_w{};
    int m_h{};
};
constexpr int areaOf(const Shape& s) { return s.area(); }   // one function, any shape
constexpr Square g_square{ 3 };                    // constexpr object of a polymorphic class
constexpr Rect g_rect{ 2, 5 };
constexpr const Shape& g_shapeRef{ g_square };     // static type Shape, dynamic type Square
static_assert(areaOf(g_square) == 9);              // dispatches to Square::area
static_assert(areaOf(g_rect) == 10);               // dispatches to Rect::area
static_assert(g_shapeRef.area() == 9);
static_assert(g_shapeRef.Shape::area() == 0);      // qualified call: no virtual dispatch
static_assert(g_square.builtAs() == 0);            // base ctor called kind() -> Shape::kind
static_assert(g_shapeRef.scaled() == 9 * 10);      // Shape's default (10), Square's body
static_assert(g_square.scaled() == 9 * 100);       // static type Square -> Square's default
constexpr int totalArea()
{
    Square s{ 4 };
    Rect r{ 3, 2 };
    Shape base{};
    std::array<const Shape*, 3> shapes{ &s, &r, &base };   // heterogeneous "container" of base pointers
    int sum{ 0 };
    for (const Shape* p : shapes)
        sum += p->area();                          // runtime-style loop, evaluated by the compiler
    return sum;                                    // 16 + 6 + 0
}
static_assert(totalArea() == 22);
constexpr int slicedArea()
{
    Square s{ 5 };
    Shape sliced{ s };                             // object slicing: only the Shape part is copied
    return sliced.area();                          // Shape::area -> 0
}
static_assert(slicedArea() == 0);
class Legacy                                       // non-constexpr virtual in the base
{
public:
    virtual int value() const { return 1; }
    constexpr virtual ~Legacy() = default;
};
class Modern : public Legacy
{
public:
    constexpr ~Modern() override {}
    constexpr int value() const override { return 2; }   // constexpr overriding non-constexpr: OK
};
class Plain : public Legacy                        // does not override value()
{
public:
    constexpr ~Plain() override {}
};
constexpr int modernValue() { Modern m{}; const Legacy& l{ m }; return l.value(); }
constexpr int plainValue() { Plain p{}; const Legacy& l{ p }; return l.value(); }
static_assert(modernValue() == 2);                 // final overrider Modern::value is constexpr
class Units                                        // consteval virtual: compile-time only interface
{
public:
    consteval virtual int scale() const { return 1; }
};
class Kilo : public Units
{
public:
    consteval int scale() const override { return 1000; }   // consteval overrides consteval: OK
};
static_assert(Kilo{}.scale() == 1000);
// static_assert(plainValue() == 1);                                     // ERROR: call to non-constexpr function Legacy::value
// class Bad1 : public Units { public: constexpr int scale() const override { return 2; } };   // ERROR: non-consteval overriding consteval
// class Bad2 : public Shape { public: consteval int area() const override { return 2; } };    // ERROR: consteval overriding non-consteval
int main()
{
    constexpr int total{ totalArea() };            // computed by the compiler
    std::cout << "areaOf(g_square)        : " << areaOf(g_square) << '\n';
    std::cout << "total area (constexpr)  : " << total << '\n';
    std::cout << "default-arg trap        : " << g_shapeRef.scaled() << " vs " << g_square.scaled() << '\n';
    std::cout << "built as (base ctor)    : " << g_square.builtAs() << '\n';
    std::cout << "sliced area             : " << slicedArea() << '\n';
    std::cout << "runtime non-constexpr   : " << plainValue() << '\n';   // fine at runtime
    return 0;
}
