// 11_6_Non-type_template_parameters/7_nttp_rules_and_allowed_arguments.cpp
// Demonstrates what may be passed as a non-type template argument, and what may not.
//
// A non-type template argument must be a CONVERTED CONSTANT EXPRESSION of the parameter's type:
//   - it must be a constant expression (a runtime variable is rejected)
//   - only non-narrowing conversions are applied: integral promotions, NON-narrowing integral
//     conversions, constexpr user-defined conversions, lvalue-to-rvalue, array/function-to-pointer,
//     qualification conversions, null pointer conversions
//     -> f<300>() for a char parameter, or f<-1>() for an unsigned parameter, is rejected
// Parameter kinds:
//   - integral, enumeration, std::nullptr_t
//   - floating-point (C++20; "double is not a valid type for a template non-type parameter" before)
//   - pointer or lvalue reference to an OBJECT or FUNCTION: the object must have static storage
//     duration (a global, static local, static member); the address of a local is not a constant
//   - pointer to MEMBER (data member or member function); there are no references to members
//   - a structural class type (C++20, see 8_class_type_nttp_and_fixed_string.cpp)
// A string literal cannot be a template argument (no linkage, no unique address); pass a
// static constexpr char array instead, or use a C++20 FixedString class type.
// static_assert on a template parameter validates it at compile-time, at the point of instantiation.
#include <cstddef>
#include <iostream>

template <char C> void printChar() { std::cout << C; }
template <unsigned U> void printUnsigned() { std::cout << U; }
template <double D> double scaled(double x) { return x * D; }          // C++20 floating-point NTTP

int g_counter{ 4 };
template <int* P> int readThrough() { return *P; }                     // pointer to object
template <int& R> int readRef() { return R; }                          // lvalue reference to object

struct Point { int x{}; int y{}; int sum() const { return x + y; } };
template <int Point::*M> int member(const Point& p) { return p.*M; }   // pointer to data member
template <int (Point::*F)() const> int callMember(const Point& p) { return (p.*F)(); }   // pointer to member function

template <std::nullptr_t N> bool isNull() { return N == nullptr; }

static constexpr char g_name[]{ "hello" };
template <const char* S> void printName() { std::cout << S; }

template <int N>
int positiveOnly()
{
    static_assert(N > 0, "positiveOnly: N must be positive");          // compile-time argument check
    return N;
}

int main()
{
    printChar<65>();                  // OK: 65 fits in char (non-narrowing conversion) -> 'A'
    // printChar<300>();              // ERROR: no matching function for call to 'printChar<300>()' (narrowing)
    // printUnsigned<-1>();           // ERROR: no matching function for call to 'printUnsigned<-1>()' (narrowing)
    printUnsigned<7>();
    std::cout << ' ' << scaled<2.5>(4.0) << ' ';

    std::cout << readThrough<&g_counter>() << readRef<g_counter>() << ' ';
    // int local{ 1 };
    // readRef<local>();              // ERROR: no matching function for call to 'readRef<local>()' (not a constant address)

    Point p{ 3, 4 };
    std::cout << member<&Point::x>(p) << callMember<&Point::sum>(p) << ' ' << isNull<nullptr>() << ' ';

    printName<g_name>();              // OK: static array has a constant address
    // printName<"hello">();          // ERROR: no matching function for call to 'printName<"hello">()'

    std::cout << ' ' << positiveOnly<3>() << '\n';
    // positiveOnly<-1>();            // ERROR: static assertion failed: positiveOnly: N must be positive
    // int n{ 3 };
    // positiveOnly<n>();             // ERROR: no matching function for call to 'positiveOnly<n>()' (n is not constant)
    return 0;
}
