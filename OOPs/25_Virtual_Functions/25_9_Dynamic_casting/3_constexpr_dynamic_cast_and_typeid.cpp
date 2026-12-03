// 25_9_Dynamic_casting/3_constexpr_dynamic_cast_and_typeid.cpp
// Demonstrates dynamic_cast, static_cast downcasts and typeid in constant expressions.
//
// - C++20 (P1327): dynamic_cast and polymorphic typeid are allowed in constant expressions. During
//   constant evaluation the compiler knows the dynamic type of every object, so no RTTI lookup is needed.
//     * dynamic_cast<Derived*>(basePtr) gives the Derived* or nullptr, as at runtime.
//     * dynamic_cast<Derived&>(baseRef) that fails would throw std::bad_cast. A throw is not allowed
//       in a constant expression, so it is a compile error ("reference dynamic_cast failed").
//       C++26 (P3068, constexpr exceptions) allows throw/catch during constant evaluation, so the
//       bad_cast could be caught there; GCC 14 does not support that yet.
// - static_cast downcast to the WRONG derived type is undefined behavior. At runtime it silently
//   "works"; in a constant expression it is a compile error ("accessing value of ... through a
//   'const Circle' glvalue"). This is the safety difference between the two casts, checked by the compiler.
// - typeid(expr) is usable in C++20 constant expressions, but comparing std::type_info objects with ==
//   is constexpr only since C++23 (P1328, __cpp_lib_constexpr_typeinfo >= 202106L). name() is never
//   constexpr. g++ 11 does not implement the C++23 part.
// - Same restrictions as at runtime: the class must be polymorphic, and dynamic_cast cannot downcast
//   through protected/private inheritance.
#include <iostream>
#include <typeinfo>
#include <version>
class Shape
{
public:
    constexpr virtual ~Shape() = default;
    constexpr virtual int area() const { return 0; }
};
class Square : public Shape
{
public:
    constexpr explicit Square(int side) : m_side{ side } {}
    constexpr ~Square() override {}                // g++ 11 workaround (25_2/3_constexpr_virtual_functions.cpp)
    constexpr int area() const override { return m_side * m_side; }
    constexpr int side() const { return m_side; }  // Square-only member: needs a downcast
private:
    int m_side{};
};
class Circle : public Shape
{
public:
    constexpr explicit Circle(int r) : m_r{ r } {}
    constexpr ~Circle() override {}
    constexpr int area() const override { return 3 * m_r * m_r; }
    constexpr int radius() const { return m_r; }
private:
    int m_r{};
};
constexpr int sideIfSquare(const Shape& s)
{
    if (const auto* sq{ dynamic_cast<const Square*>(&s) })   // pointer form: nullptr on failure
        return sq->side();
    return -1;
}
constexpr bool pointerCasts()
{
    Square sq{ 4 };
    Circle c{ 2 };
    return sideIfSquare(sq) == 4 && sideIfSquare(c) == -1;   // success and failure, both at compile time
}
static_assert(pointerCasts());
constexpr int referenceCast()
{
    Square sq{ 7 };
    const Shape& s{ sq };
    const Square& back{ dynamic_cast<const Square&>(s) };    // succeeds: no exception
    return back.side();
}
static_assert(referenceCast() == 7);
constexpr int countSquares()
{
    Square a{ 1 };
    Circle b{ 1 };
    Square c{ 2 };
    const Shape* shapes[]{ &a, &b, &c };
    int count{ 0 };
    for (const Shape* p : shapes)
        if (dynamic_cast<const Square*>(p))
            ++count;
    return count;
}
static_assert(countSquares() == 2);
constexpr int staticDowncastOk()
{
    Square sq{ 3 };
    const Shape& s{ sq };
    return static_cast<const Square&>(s).side();             // correct type: fine
}
static_assert(staticDowncastOk() == 3);
constexpr int staticDowncastWrong()
{
    Square sq{ 3 };
    const Shape& s{ sq };
    return static_cast<const Circle&>(s).radius();           // wrong type: undefined behavior
}
constexpr int failedReferenceCast()
{
    Square sq{ 3 };
    const Shape& s{ sq };
    return dynamic_cast<const Circle&>(s).radius();          // would throw std::bad_cast
}
constexpr const std::type_info& typeOf(const Shape& s) { return typeid(s); }   // C++20: typeid in constexpr
constexpr Square g_square{ 2 };
constexpr const Shape& g_shape{ g_square };
constexpr const std::type_info& g_type{ typeOf(g_shape) };   // C++20: polymorphic typeid evaluated by the compiler
#if defined(__cpp_lib_constexpr_typeinfo) && __cpp_lib_constexpr_typeinfo >= 202106L
constexpr bool sameDynamicType()
{
    Square a{ 1 };
    Square b{ 2 };
    Circle c{ 1 };
    const Shape& ra{ a };
    return typeid(ra) == typeid(Square) && typeOf(a) == typeOf(b) && typeOf(a) != typeOf(c);
}
static_assert(sameDynamicType());                            // C++23: type_info::operator== is constexpr
#endif
// static_assert(staticDowncastWrong() == 3);                // ERROR: accessing value through a 'const Circle' glvalue (bad static_cast)
// static_assert(failedReferenceCast() == 3);                // ERROR: reference dynamic_cast failed (would throw std::bad_cast)
int main()
{
    Square sq{ 5 };
    const Shape& s{ sq };
    std::cout << std::boolalpha;
    std::cout << "pointer casts (constexpr) : " << pointerCasts() << '\n';
    std::cout << "squares counted           : " << countSquares() << '\n';
    std::cout << "typeid name (runtime only): " << typeOf(s).name() << '\n';
    std::cout << "constexpr typeid name     : " << g_type.name() << '\n';   // the reference is constexpr, name() runs at runtime
#if defined(__cpp_lib_constexpr_typeinfo) && __cpp_lib_constexpr_typeinfo >= 202106L
    std::cout << "C++23 constexpr typeid == : " << sameDynamicType() << '\n';
#else
    std::cout << "constexpr type_info == needs C++23 (__cpp_lib_constexpr_typeinfo)\n";
#endif
    try
    {
        std::cout << failedReferenceCast() << '\n';           // at runtime the cast throws
    }
    catch (const std::bad_cast& e)
    {
        std::cout << "runtime reference cast    : caught std::bad_cast\n";
    }
    return 0;
}
