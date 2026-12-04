// 12_8_Type_deduction_with_pointers_references_and_const/5_type_deduction_for_constexpr_references.cpp
// Demonstrates type deduction (auto) when the initializer is a constexpr function returning a
// const reference. static_assert(std::is_same_v<...>) proves each deduced type.
//
// Rules used (Section 12.8):
//   - auto drops the reference, then drops the now top-level const  -> plain value type (a copy)
//   - auto& keeps low-level const (it must: the referent is const)  -> const T&
//   - constexpr is never deduced and is not part of the type; writing constexpr makes the variable
//     const (top-level) and requires a constant-expression initializer
//
// getConstRef() returns a reference to g_str, a global with static storage duration, so the
// result can be used in constant expressions and can initialize a constexpr reference.
#include <iostream>
#include <string>
#include <string_view>
#include <type_traits>

constexpr std::string_view g_str{ "global_string" };   // global constexpr (implicitly const)

constexpr const std::string_view& getConstRef()         // constexpr function returning const std::string_view&
{
    return g_str;
}

int main()
{
    std::string str1{ "main_string" };

    auto ref1{ getConstRef() };                        // reference and const dropped: a COPY of type std::string_view
    static_assert(std::is_same_v<decltype(ref1), std::string_view>);
    constexpr auto ref1_constexpr{ getConstRef() };    // copy, made constexpr (so const std::string_view)
    static_assert(std::is_same_v<decltype(ref1_constexpr), const std::string_view>);

    std::cout << "ref1 : " << ref1 << '\n';
    ref1 = str1;                                       // fine: ref1 is an independent, non-const copy
    std::cout << "ref1 after reassignment : " << ref1 << '\n';
    std::cout << "g_str is unchanged : " << getConstRef() << '\n';
    std::cout << "--------------------------------------------------------------------------------\n";

    auto& ref2{ getConstRef() };                       // reference kept, low-level const kept: const std::string_view&
    static_assert(std::is_same_v<decltype(ref2), const std::string_view&>);
    constexpr const auto& ref2_constexpr{ getConstRef() };   // constexpr reference to g_str (static storage: allowed)
    static_assert(std::is_same_v<decltype(ref2_constexpr), const std::string_view&>);
    static_assert(&ref2_constexpr == &g_str);          // it really refers to g_str

    std::cout << "ref2 : " << ref2 << '\n';
    // ref2 = str1;                                    // ERROR: passing 'const std::basic_string_view<char>' as 'this' argument
                                                       // discards qualifiers (ref2 refers to const g_str)
    std::cout << "ref2_constexpr.size() at compile-time : " << std::integral_constant<std::size_t, ref2_constexpr.size()>::value << '\n';
    return 0;
}
