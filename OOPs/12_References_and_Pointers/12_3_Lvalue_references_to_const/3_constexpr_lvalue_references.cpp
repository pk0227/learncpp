// 12_3_Lvalue_references_to_const/3_constexpr_lvalue_references.cpp
// Demonstrates constexpr references.
//
// - A constexpr reference must bind to an object whose ADDRESS is a constant expression: an object
//   with static storage duration (global, static local, static member) or a subobject of one.
// - constexpr applies to the REFERENCE, not to the referred object: through constexpr int& the
//   object can still be modified at runtime. To refer to a const object, write const too:
//   constexpr const int&.
// - Reading the VALUE through a constexpr reference at compile-time additionally requires the
//   referred object to be usable in constant expressions (constexpr, or const int with a constant
//   initializer). A constexpr reference to a plain global int is valid, but its value is not a
//   compile-time constant.
// - A constexpr const reference to a temporary (constexpr const int& r{ 5 };) is fine at namespace
//   scope or as a static local, because the temporary then gets static storage. As an ordinary
//   local, the temporary lives on the stack: error.
#include <iostream>

int g_x{ 6 };
const int g_limit{ 50 };
constexpr const int& g_tempRef{ 5 };    // temporary with static storage: OK

int main()
{
    constexpr int& ref1{ g_x };         // ok, can bind to global
    ref1 = 7;                           // modifies g_x through ref1. constexpr doesnt apply const to the object being referred.
                                        // constexpr allows the reference to be used in a constant expression.
    // static_assert(ref1 == 7);        // ERROR: the value of 'g_x' is not usable in a constant expression
    static int st_int{ 10 };
    constexpr int& ref2{ st_int };      // ok, can bind to static local
    ref2 = 15;                          // modifies st_int through ref2
    int local_int{ 20 };
    // constexpr int& ref3{ local_int };   // ERROR: 'local_int' is not a constant expression (can't bind to non-static object)
    static const int st_const_int_var{ 100 };
    constexpr const int& ref4{ st_const_int_var };  // needs both constexpr and const. Because constexpr allows the reference to be used in a constant expression.
                                                    // const is needed because st_const_int_var is const.
                                                    // When defining a constexpr reference to a const variable, we need to apply both constexpr (which applies to the reference) and const (which applies to the type being referenced).
    // ref4 = 200;                                  // ERROR: assignment of read-only reference 'ref4'
    static_assert(ref4 == 100);         // OK: the referred object is const int with a constant initializer
    constexpr const int& ref5{ g_limit };
    static_assert(ref5 == 50);
    static_assert(g_tempRef == 5);
    // constexpr const int& ref6{ 5 };  // ERROR: as a local, the temporary has automatic storage
    static constexpr const int& ref7{ 5 };   // OK: static local, the temporary gets static storage

    std::cout << g_x << ' ' << st_int << ' ' << local_int << ' ' << ref7 << '\n';
    std::cout << "Thanks!\n";
    return 0;
}
