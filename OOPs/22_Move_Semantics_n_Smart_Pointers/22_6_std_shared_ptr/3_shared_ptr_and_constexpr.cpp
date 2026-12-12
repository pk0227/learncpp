// 22_6_std_shared_ptr/3_shared_ptr_and_constexpr.cpp
// Demonstrates what std::shared_ptr / std::weak_ptr can and cannot do at compile time.
//
// - C++11..C++23: std::shared_ptr and std::weak_ptr are NOT literal types (non-trivial, non-constexpr
//   destructor that decrements an atomic reference count). So:
//     * constexpr std::shared_ptr<int> p{};      -> error, "not literal", even when null
//     * using make_shared inside a constant-evaluated function -> error
//   C++20 and earlier reject a non-literal local variable in ANY constexpr function body. C++23
//   (P2448) allows writing such a constexpr function, but calling it in a constant expression
//   still fails.
// - What DOES work since C++11: the default constructor and the nullptr constructor are constexpr.
//   So an EMPTY shared_ptr / weak_ptr global can be constinit (C++20): it is constant-initialized,
//   which avoids the static initialization order fiasco, and is assigned later at runtime.
//   constinit only needs constant INITIALIZATION; unlike constexpr it does not need a literal type
//   or constant destruction.
// - std::unique_ptr is constexpr in C++23 (P2273), see 22_5_std_unique_ptr/4_constexpr_unique_ptr.cpp.
// - C++26 (note only, not testable on GCC 14): P3037R6 "constexpr std::shared_ptr and friends" makes
//   shared_ptr, weak_ptr, make_shared, enable_shared_from_this etc. usable in constant evaluation,
//   signalled by __cpp_lib_constexpr_memory >= 202506L. As with unique_ptr, the memory must be
//   freed before the evaluation ends. It relies on C++26 constexpr cast from void* (P2738),
//   which GCC 14 already supports.
#include <iostream>
#include <memory>
#include <type_traits>
constinit std::shared_ptr<int> g_config{};         // OK: constexpr default ctor, empty
constinit std::shared_ptr<int> g_cache{ nullptr }; // OK: constexpr nullptr ctor
constinit std::weak_ptr<int> g_observer{};         // OK: constexpr default ctor
static_assert(!std::is_trivially_destructible_v<std::shared_ptr<int>>);   // why it is not literal
static_assert(std::is_nothrow_default_constructible_v<std::weak_ptr<int>>);
// constexpr std::shared_ptr<int> g_null{};         // ERROR: the type of constexpr variable is not literal
// constexpr int f() { auto p{ std::make_shared<int>(1) }; return *p; } static_assert(f() == 1);   // ERROR: shared_ptr not usable in constant expression
#if defined(__cpp_lib_constexpr_memory) && __cpp_lib_constexpr_memory >= 202506L
constexpr int sharedCount()                        // C++26 only (P3037)
{
    auto a{ std::make_shared<int>(7) };
    auto b{ a };                                   // use_count 2
    std::weak_ptr<int> w{ a };
    return static_cast<int>(a.use_count()) * 10 + *w.lock();   // 2*10 + 7, lock adds a temporary owner
}
static_assert(sharedCount() == 37);
#endif
int main()
{
    std::cout << std::boolalpha;
    std::cout << "constinit empty shared_ptr is null: " << (g_config == nullptr) << '\n';
    g_config = std::make_shared<int>(42);          // runtime assignment after static init
    g_observer = g_config;
    std::cout << "after runtime assignment          : " << *g_config
              << ", use_count " << g_config.use_count()
              << ", weak expired " << g_observer.expired() << '\n';
#if defined(__cpp_lib_constexpr_memory) && __cpp_lib_constexpr_memory >= 202506L
    std::cout << "C++26 constexpr shared_ptr        : " << sharedCount() << '\n';
#else
    std::cout << "constexpr std::shared_ptr needs C++26 (__cpp_lib_constexpr_memory >= 202506L)\n";
#endif
    return 0;
}
