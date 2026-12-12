// 22_5_std_unique_ptr/4_constexpr_unique_ptr.cpp
// Demonstrates std::unique_ptr in constant expressions (C++23) and constinit smart pointers.
//
// - C++23 (P2273, feature macro __cpp_lib_constexpr_memory >= 202202L): almost all of std::unique_ptr
//   is constexpr: constructors, destructor, std::make_unique, move, reset, release, get, operator*,
//   operator->, operator[] for unique_ptr<T[]>, comparisons, std::make_unique_for_overwrite, and
//   custom deleters with a constexpr operator(). This builds on C++20 constexpr new/delete (Chapter 19).
//   Not constexpr: operator<< (stream output). Reading a make_unique_for_overwrite value before
//   writing it is a compile error (uninitialized read), like any uninitialized object in constexpr.
// - Same rule as all constexpr allocation: memory allocated during constant evaluation must be freed
//   before the evaluation ends ("transient allocation"). So:
//     * a unique_ptr used INSIDE a constexpr function is fine (its destructor frees the memory),
//     * a constexpr VARIABLE of type unique_ptr must be null (constexpr std::unique_ptr<int> p{};),
//       an owning one is an error because the memory would survive into the program,
//     * release() without a matching delete is a compile-time leak error.
// - C++20 and earlier: std::unique_ptr is NOT a literal type in constant expressions (non-constexpr
//   destructor), so it cannot be used in a constexpr function that is constant-evaluated.
//   But its default constructor and nullptr constructor have been constexpr since C++11, so an EMPTY
//   unique_ptr can be constinit (static initialization, no "static initialization order fiasco").
// - std::shared_ptr and std::weak_ptr are NOT constexpr in C++23. C++26 adds them (P3037R6,
//   __cpp_lib_constexpr_memory >= 202506L), but GCC 14 does not implement it yet, see
//   22_6_std_shared_ptr/3_shared_ptr_and_constexpr.cpp.
// - GCC: constexpr unique_ptr needs g++ 12 or newer with -std=c++23. g++ 11 compiles only the
//   constinit part of this file.
#include <iostream>
#include <memory>
#include <utility>
constinit std::unique_ptr<int> g_lazy{};           // C++20: empty unique_ptr, constant-initialized
constinit std::unique_ptr<int[]> g_lazyArray{ nullptr };
#if defined(__cpp_lib_constexpr_memory) && __cpp_lib_constexpr_memory >= 202202L
constexpr int basicOwnership()
{
    std::unique_ptr<int> p{ std::make_unique<int>(5) };   // allocated during constant evaluation
    *p += 1;
    std::unique_ptr<int> q{ std::move(p) };               // ownership moves, p becomes null
    if (p)                                                // explicit operator bool is constexpr
        return -1;
    q.reset(new int{ 10 });                               // old int (6) deleted by reset
    return *q;                                            // q's destructor frees the 10
}
static_assert(basicOwnership() == 10);
constexpr int releaseAndDelete()
{
    auto p{ std::make_unique<int>(3) };
    int* raw{ p.release() };                              // p no longer owns the int
    int value{ *raw };
    delete raw;                                           // we own it now: must delete
    return value;
}
static_assert(releaseAndDelete() == 3);
constexpr int sumArray(int n)
{
    auto arr{ std::make_unique<int[]>(n) };               // unique_ptr<int[]>: uses delete[]
    for (int i{ 0 }; i < n; ++i)
        arr[i] = i + 1;
    int sum{ 0 };
    for (int i{ 0 }; i < n; ++i)
        sum += arr[i];
    return sum;
}
static_assert(sumArray(4) == 10);
struct CountingDeleter                                    // stateful deleter, operator() is constexpr
{
    int* deletions{};
    constexpr void operator()(int* p) const
    {
        ++*deletions;
        delete p;
    }
};
constexpr int customDeleter()
{
    int deletions{ 0 };
    {
        std::unique_ptr<int, CountingDeleter> p{ new int{ 1 }, CountingDeleter{ &deletions } };
        p.reset(new int{ 2 });                            // deletes the 1 through the deleter
    }                                                     // deletes the 2 through the deleter
    return deletions;
}
static_assert(customDeleter() == 2);
struct Shape
{
    constexpr virtual ~Shape() = default;                 // C++20: constexpr virtual destructor
    constexpr virtual int area() const = 0;               // C++20: constexpr virtual function
};
struct Square : Shape
{
    int side{};
    constexpr explicit Square(int s) : side{ s } {}
    constexpr int area() const override { return side * side; }
};
constexpr int polymorphicArea()
{
    std::unique_ptr<Shape> s{ std::make_unique<Square>(3) };   // Derived* -> Base* conversion
    return s->area();                                          // virtual call at compile time
}                                                              // virtual dtor deletes a Square
static_assert(polymorphicArea() == 9);
constexpr std::unique_ptr<int> g_null{};                  // OK: null, nothing to free
static_assert(g_null == nullptr);
constexpr int leakByRelease()
{
    auto p{ std::make_unique<int>(1) };
    int* raw{ p.release() };                              // nobody deletes raw
    return *raw;
}
// static_assert(leakByRelease() == 1);                  // ERROR: allocated storage has not been deallocated (release() leak)
// constexpr std::unique_ptr<int> g_owning{ std::make_unique<int>(1) };   // ERROR: memory would outlive constant evaluation
#endif
int main()
{
    std::cout << std::boolalpha;
    std::cout << "constinit empty unique_ptr is null: " << (g_lazy == nullptr) << '\n';
    g_lazy = std::make_unique<int>(99);                   // normal runtime use afterwards
    std::cout << "after runtime assignment          : " << *g_lazy << '\n';
#if defined(__cpp_lib_constexpr_memory) && __cpp_lib_constexpr_memory >= 202202L
    constexpr int a{ basicOwnership() };                  // all computed by the compiler
    constexpr int b{ sumArray(4) };
    constexpr int c{ customDeleter() };
    constexpr int d{ polymorphicArea() };
    std::cout << "C++23 constexpr unique_ptr        : " << a << ' ' << b << ' ' << c << ' ' << d << '\n';
#else
    std::cout << "constexpr std::unique_ptr needs C++23 (__cpp_lib_constexpr_memory >= 202202L)\n";
#endif
    return 0;
}
