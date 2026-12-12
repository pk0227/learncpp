// 14_15_Constexpr_aggregates_n_classes/5_literal_type_rules.cpp
// Demonstrates which class types are LITERAL TYPES (types whose objects can be constexpr).
//
// A class type is a literal type if ALL of these hold (C++20 rules):
//   1. Its destructor is constexpr. A trivial (compiler-generated, does-nothing) destructor counts.
//      Before C++20 the destructor had to be trivial: any user-written destructor made the type
//      non-literal.
//   2. It is an aggregate (no user-declared constructors, see Section 1), a lambda closure type,
//      OR it has at least one constexpr constructor that is not a copy/move constructor.
//   3. Every non-static data member and every base class is a non-volatile literal type.
// Other literal types: scalars (int, double, pointers, enums), references, arrays of literal types.
// Constructors of classes with VIRTUAL base classes can never be constexpr (still true in C++26).
//
// There is no reliable trait to test this: std::is_literal_type was deprecated in C++17 and
// removed in C++20. Test by creating a constexpr object, as below.
//
// Uncomment one ERROR line at a time to see each rule fail.
#include <iostream>
#include <string>

struct AggregateLiteral { int x{}; double y{}; };            // aggregate, literal members -> literal

class WithConstexprCtor                                       // non-aggregate with constexpr ctor -> literal
{
    int m_v{};
public:
    constexpr WithConstexprCtor(int v) : m_v{ v } {}
    constexpr int get() const { return m_v; }
};

class NoConstexprCtor                                         // non-aggregate, ctor not constexpr -> NOT literal
{
    int m_v{};
public:
    NoConstexprCtor(int v) : m_v{ v } {}
};

struct VolatileMember { volatile int v{ 1 }; };              // volatile member -> NOT literal

struct UserDtor                                               // non-constexpr user-written dtor -> NOT literal
{
    ~UserDtor() {}
};

struct ConstexprDtor                                          // constexpr dtor (C++20) -> literal
{
    constexpr ~ConstexprDtor() {}
};

struct Base {};
struct VirtualBase : virtual Base                             // virtual base -> no constexpr ctor possible
{
    VirtualBase() {}
    // constexpr VirtualBase() {}        // ERROR: 'struct VirtualBase' has virtual base classes
};

struct HoldsString { std::string s; };                       // aggregate whose member is std::string

int main()
{
    constexpr AggregateLiteral a{ 1, 2.5 };
    constexpr WithConstexprCtor b{ 7 };
    constexpr ConstexprDtor d{};
    static_assert(a.x == 1 && b.get() == 7);
    (void)d;

    // constexpr NoConstexprCtor c{ 5 };   // ERROR: the type 'const NoConstexprCtor' of 'constexpr' variable 'c' is not literal
    // constexpr VolatileMember v{};       // ERROR: the type 'const VolatileMember' of 'constexpr' variable 'v' is not literal
    // constexpr UserDtor u{};             // ERROR: the type 'const UserDtor' of 'constexpr' variable 'u' is not literal

    // std::string has a constexpr destructor since C++20 (library support: GCC 12+), so HoldsString
    // is then a literal type: it can be used INSIDE constant evaluation. A constexpr VARIABLE of it
    // is still limited by the "no heap memory may survive" rule (see Chapter 5, Constexpr Strings).
#if defined(__cpp_lib_constexpr_string) && __cpp_lib_constexpr_string >= 201907L
    constexpr auto len{ [] { HoldsString h{ "hi" }; return h.s.size(); }() };
    static_assert(len == 2);
    std::cout << "HoldsString is a literal type here (C++20 constexpr std::string)\n";
#else
    std::cout << "HoldsString is not a literal type here (library lacks constexpr std::string)\n";
#endif

    std::cout << a.x << ' ' << b.get() << '\n';
    return 0;
}
