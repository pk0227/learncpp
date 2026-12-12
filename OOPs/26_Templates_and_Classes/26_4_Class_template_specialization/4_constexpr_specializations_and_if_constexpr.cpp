// 26_4_Class_template_specialization/4_constexpr_specializations_and_if_constexpr.cpp
// Demonstrates specializations evaluated at compile-time, and if constexpr as an alternative.
//
// 1. Full function template specializations are NOT implicitly inline (Section 3), so in a header
//    they need "inline". A CONSTEXPR specialization is implicitly inline (constexpr implies inline),
//    so it is safe in a header as written below.
// 2. Class template specializations can carry compile-time data: a partial specialization for
//    pointers (Section 6) that exposes static constexpr members acts as a compile-time "type trait".
// 3. A specialization like Storage8<bool> (Section 4) can be fully constexpr and checked with
//    static_assert, including its size: 8 bools packed into 1 byte.
// 4. if constexpr (C++17) can replace a small specialization: ONE template whose branches are chosen
//    per type at compile-time. Prefer it when the difference is a few lines; prefer a specialization
//    when the whole class layout differs (like Storage8<bool>).
//    (if constexpr in depth: F_Constexpr_functions, Section 5.)
// 5. C++20 requires-clauses are a modern alternative to static_assert for rejecting types:
//    template <typename T> requires (!std::is_pointer_v<T>) class Storage { ... };
#include <iostream>
#include <type_traits>

template <typename T>
constexpr T zero() { return T{}; }
template <>
constexpr double zero<double>() { return 0.0; }                // implicitly inline: header-safe

template <typename T>
struct Kind { static constexpr const char* name{ "value" }; static constexpr bool isPointer{ false }; };
template <typename T>
struct Kind<T*> { static constexpr const char* name{ "pointer" }; static constexpr bool isPointer{ true }; };

template <typename T>
class Storage8
{
    T m_data[8]{};
public:
    constexpr void set(int i, const T& v) { m_data[i] = v; }
    constexpr const T& get(int i) const { return m_data[i]; }
};

template <>
class Storage8<bool>                                          // packs 8 bools into one byte
{
    unsigned char m_bits{};
public:
    constexpr void set(int i, bool v)
    {
        const unsigned char mask{ static_cast<unsigned char>(1u << i) };
        m_bits = v ? static_cast<unsigned char>(m_bits | mask) : static_cast<unsigned char>(m_bits & ~mask);
    }
    constexpr bool get(int i) const { return (m_bits >> i) & 1u; }
};

constexpr bool storageCheck()
{
    Storage8<bool> s{};
    s.set(3, true);
    s.set(5, true);
    s.set(3, false);
    return !s.get(3) && s.get(5);
}

template <typename T>
constexpr int bitsNeeded()                                    // one template instead of a specialization
{
    if constexpr (std::is_same_v<T, bool>)
        return 1;
    else
        return static_cast<int>(8 * sizeof(T));
}

int main()
{
    static_assert(zero<double>() == 0.0 && zero<int>() == 0);
    static_assert(Kind<int*>::isPointer && !Kind<int>::isPointer);
    static_assert(storageCheck());
    static_assert(sizeof(Storage8<bool>) == 1 && sizeof(Storage8<int>) == 8 * sizeof(int));
    static_assert(bitsNeeded<bool>() == 1 && bitsNeeded<int>() == 32);

    std::cout << Kind<double*>::name << ' ' << Kind<double>::name << ' ' << sizeof(Storage8<bool>) << ' '
              << bitsNeeded<char>() << '\n';
    return 0;
}
