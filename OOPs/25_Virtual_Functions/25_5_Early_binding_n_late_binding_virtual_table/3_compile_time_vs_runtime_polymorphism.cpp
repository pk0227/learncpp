// 25_5_Early_binding_n_late_binding_virtual_table/3_compile_time_vs_runtime_polymorphism.cpp
// Demonstrates the ways to get polymorphic behavior that the compiler can evaluate (constexpr),
// and how they relate to early binding (static dispatch) and late binding (dynamic dispatch).
//
// 1. constexpr virtual functions (C++20): still LATE binding by language rules (vtable at runtime),
//    but when the call happens during constant evaluation the compiler knows the dynamic type and
//    calls the final overrider directly. At runtime the same function uses the vtable as usual.
// 2. CRTP (Curiously Recurring Template Pattern, Chapter 24): Base<Derived> calls Derived through
//    static_cast<const Derived&>(*this). EARLY binding: no vptr, no vtable, every call can be inlined,
//    and it has been constexpr-friendly since C++11/14. Cost: no common base type, so no
//    heterogeneous container of Base<...>.
// 3. C++23 "deducing this" (explicit object parameter, P0847): the CRTP idea without templating the
//    base: template <typename Self> constexpr int area(this const Self& self). Feature macro
//    __cpp_explicit_this_parameter (GCC 14; not g++ 11).
// 4. std::variant + std::visit (C++17, constexpr): a closed set of types with value semantics.
//    Early binding per alternative (the visitor is instantiated for each type), works in constexpr,
//    and DOES allow a heterogeneous container (std::array<std::variant<...>, N>).
// - The final specifier helps early binding at runtime: a call through a final class (or a final
//   function) cannot be overridden further, so the compiler can devirtualize it.
// - Interview summary: "virtual = open set of types, decided at runtime (but constexpr-capable since
//   C++20); CRTP / deducing this / templates = decided at compile time; variant = closed set, value
//   semantics, constexpr."
#include <array>
#include <iostream>
#include <variant>
class Shape                                        // 1. classic runtime polymorphism, constexpr-capable
{
public:
    constexpr virtual ~Shape() = default;
    constexpr virtual int area() const = 0;
};
class VSquare final : public Shape                 // final: calls on VSquare can be devirtualized
{
public:
    constexpr explicit VSquare(int s) : m_s{ s } {}
    constexpr ~VSquare() override {}               // g++ 11 workaround (25_2/3_constexpr_virtual_functions.cpp)
    constexpr int area() const override { return m_s * m_s; }
private:
    int m_s{};
};
static_assert(VSquare{ 3 }.area() == 9);           // dynamic dispatch rules, evaluated by the compiler
template <typename Derived>
class CrtpShape                                    // 2. CRTP: static polymorphism
{
public:
    constexpr int area() const { return self().areaImpl(); }   // resolved at compile time, no vtable
    constexpr int doubled() const { return 2 * area(); }       // shared code in the base
private:
    constexpr const Derived& self() const { return static_cast<const Derived&>(*this); }
};
class CSquare : public CrtpShape<CSquare>
{
public:
    constexpr explicit CSquare(int s) : m_s{ s } {}
    constexpr int areaImpl() const { return m_s * m_s; }
private:
    int m_s{};
};
class CRect : public CrtpShape<CRect>
{
public:
    constexpr CRect(int w, int h) : m_w{ w }, m_h{ h } {}
    constexpr int areaImpl() const { return m_w * m_h; }
private:
    int m_w{};
    int m_h{};
};
template <typename T>
constexpr int areaOf(const CrtpShape<T>& s) { return s.area(); }   // one function template per shape type
static_assert(areaOf(CSquare{ 4 }) == 16);
static_assert(CRect{ 2, 3 }.doubled() == 12);
static_assert(sizeof(CSquare) == sizeof(int));     // no vptr
static_assert(sizeof(VSquare) > sizeof(int));      // has a vptr
#if defined(__cpp_explicit_this_parameter)
class ThisShape                                    // 3. C++23 deducing this: base is NOT a template
{
public:
    template <typename Self>
    constexpr int doubled(this const Self& self) { return 2 * self.areaImpl(); }   // Self = the real type
};
class TSquare : public ThisShape
{
public:
    constexpr explicit TSquare(int s) : m_s{ s } {}
    constexpr int areaImpl() const { return m_s * m_s; }
private:
    int m_s{};
};
static_assert(TSquare{ 5 }.doubled() == 50);
#endif
struct Circle { int r{}; constexpr int area() const { return 3 * r * r; } };   // 4. plain value types
struct Rect { int w{}; int h{}; constexpr int area() const { return w * h; } };
using AnyShape = std::variant<Circle, Rect>;
constexpr int totalArea()
{
    std::array<AnyShape, 3> shapes{ Circle{ 1 }, Rect{ 2, 3 }, Circle{ 2 } };   // heterogeneous, no pointers
    int sum{ 0 };
    for (const AnyShape& s : shapes)
        sum += std::visit([](const auto& shape) { return shape.area(); }, s);    // generic lambda visitor
    return sum;                                    // 3 + 6 + 12
}
static_assert(totalArea() == 21);
int main()
{
    VSquare v{ 3 };
    const Shape& ref{ v };                         // runtime: real vtable call
    std::cout << "virtual (runtime call)   : " << ref.area() << '\n';
    std::cout << "CRTP areaOf(CSquare{4})  : " << areaOf(CSquare{ 4 }) << '\n';
#if defined(__cpp_explicit_this_parameter)
    std::cout << "deducing this (C++23)    : " << TSquare{ 5 }.doubled() << '\n';
#else
    std::cout << "deducing this needs C++23 (__cpp_explicit_this_parameter)\n";
#endif
    constexpr int total{ totalArea() };            // computed by the compiler
    std::cout << "variant + visit total    : " << total << '\n';
    std::cout << "sizeof CSquare / VSquare : " << sizeof(CSquare) << " / " << sizeof(VSquare) << '\n';
    return 0;
}
