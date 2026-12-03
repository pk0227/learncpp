// 22_3_Move_constructors_n_move_assignment/7_constexpr_move_semantics.cpp
// Demonstrates move semantics inside constant expressions, checked with static_assert.
//
// - A move constructor and move assignment can be constexpr (C++11/14 rules, like any constructor
//   or member function). A defaulted move is implicitly constexpr when every member's move is.
// - C++20: a class that OWNS heap memory can be fully constexpr (new/delete in constexpr, constexpr
//   destructor, Chapter 19 and F_Constexpr_functions Section 8). So a real Rule-of-Five resource
//   class can be moved at compile time, as long as all memory is freed before evaluation ends.
// - Utilities and their constexpr status:
//     std::move, std::forward, std::move_if_noexcept : constexpr since C++14 (they are just casts)
//     std::swap, std::exchange                       : constexpr since C++20 (C++17 fails)
// - Constant evaluation CHECKS the move code: a move that forgets to null the source (double
//   delete), reads a moved-from null pointer, or leaks the old buffer in move assignment is a
//   compile error inside static_assert, while at runtime it is silent undefined behavior or a leak.
// - std::move on a const object silently COPIES (const T&& binds to const T&, not T&&). The counters
//   below prove it at compile time.
#include <iostream>
#include <utility>                                 // std::move, std::forward, std::swap, std::exchange
#include <type_traits>
class Buffer                                       // Rule of Five, every member constexpr (C++20)
{
    int* m_data{};
    int m_size{};
public:
    constexpr explicit Buffer(int size) : m_data{ new int[size]{} }, m_size{ size } {}
    constexpr Buffer(const Buffer& other) : m_data{ new int[other.m_size] }, m_size{ other.m_size }
    {
        for (int i{ 0 }; i < m_size; ++i)
            m_data[i] = other.m_data[i];           // deep copy
    }
    constexpr Buffer(Buffer&& other) noexcept
        : m_data{ std::exchange(other.m_data, nullptr) },   // steal the pointer, leave source null
          m_size{ std::exchange(other.m_size, 0) }
    {
    }
    constexpr Buffer& operator=(const Buffer& other)
    {
        if (this != &other)
        {
            Buffer tmp{ other };                   // copy-and-swap: copy first (strong guarantee)
            swap(*this, tmp);                      // our own swap, not std::swap on Buffer
        }
        return *this;
    }
    constexpr Buffer& operator=(Buffer&& other) noexcept
    {
        if (this != &other)
        {
            delete[] m_data;                       // free OUR old buffer first, or it leaks
            m_data = std::exchange(other.m_data, nullptr);
            m_size = std::exchange(other.m_size, 0);
        }
        return *this;
    }
    constexpr ~Buffer() { delete[] m_data; }       // delete[] on nullptr is fine, also in constexpr
    friend constexpr void swap(Buffer& a, Buffer& b) noexcept
    {
        std::swap(a.m_data, b.m_data);             // std::swap on int* and int: constexpr in C++20
        std::swap(a.m_size, b.m_size);
    }
    constexpr int& operator[](int i) { return m_data[i]; }
    constexpr int size() const { return m_size; }
    constexpr bool empty() const { return m_data == nullptr; }
};
constexpr bool testMoveConstruct()
{
    Buffer a{ 3 };
    a[0] = 7;
    Buffer b{ std::move(a) };                      // move ctor: b owns the memory, a is empty
    return b[0] == 7 && b.size() == 3 && a.empty() && a.size() == 0;
}                                                  // a frees nullptr, b frees the array: no leak
constexpr bool testMoveAssign()
{
    Buffer a{ 2 };
    Buffer b{ 5 };                                 // b's old array must be freed by operator=
    a[1] = 42;
    b = std::move(a);
    return b[1] == 42 && b.size() == 2 && a.empty();
}
constexpr bool testSwapAndCopyAssign()
{
    Buffer a{ 1 };
    Buffer b{ 2 };
    a[0] = 1;
    b[0] = 2;
    swap(a, b);                                    // found by ADL (hidden friend)
    Buffer c{ 4 };
    c = a;                                         // copy assignment via copy-and-swap
    return a[0] == 2 && b[0] == 1 && c[0] == 2 && c.size() == 2;
}
static_assert(testMoveConstruct());
static_assert(testMoveAssign());
static_assert(testSwapAndCopyAssign());
struct Counter                                     // counts how it was constructed
{
    int copies{};
    int moves{};
    constexpr Counter() = default;
    constexpr Counter(const Counter& o) : copies{ o.copies + 1 }, moves{ o.moves } {}
    constexpr Counter(Counter&& o) noexcept : copies{ o.copies }, moves{ o.moves + 1 } {}
};
constexpr bool testConstMoveCopies()
{
    const Counter a{};
    Counter b{ std::move(a) };                     // std::move(a) is const Counter&& -> COPY ctor
    Counter c{};
    Counter d{ std::move(c) };                     // non-const -> move ctor
    return b.copies == 1 && b.moves == 0 && d.moves == 1 && d.copies == 0;
}
static_assert(testConstMoveCopies());
template <typename T>
constexpr Counter makeFrom(T&& arg)
{
    return Counter{ std::forward<T>(arg) };        // perfect forwarding in a constant expression
}
constexpr bool testForward()
{
    Counter c{};
    Counter fromLvalue{ makeFrom(c) };             // forwards as lvalue -> copy
    Counter fromRvalue{ makeFrom(Counter{}) };     // forwards as rvalue -> move
    return fromLvalue.copies == 1 && fromRvalue.moves == 1;
}
static_assert(testForward());
struct ThrowingMove                                // move ctor NOT noexcept
{
    int copies{};
    constexpr ThrowingMove() = default;
    constexpr ThrowingMove(const ThrowingMove& o) : copies{ o.copies + 1 } {}
    constexpr ThrowingMove(ThrowingMove&&) {}
};
constexpr bool testMoveIfNoexcept()
{
    Counter c{};
    Counter c2{ std::move_if_noexcept(c) };        // noexcept move -> moves
    ThrowingMove t{};
    ThrowingMove t2{ std::move_if_noexcept(t) };   // throwing move + copyable -> copies
    return c2.moves == 1 && t2.copies == 1;
}
static_assert(testMoveIfNoexcept());
constexpr int exchangeDemo()
{
    int value{ 10 };
    int old{ std::exchange(value, 20) };           // returns old value, assigns new: constexpr C++20
    return old * 100 + value;                      // 10*100 + 20
}
static_assert(exchangeDemo() == 1020);
// std::move is a cast: noexcept and usable in unevaluated contexts.
static_assert(noexcept(std::move(std::declval<Buffer&>())));
static_assert(std::is_same_v<decltype(std::move(std::declval<const Counter&>())), const Counter&&>);
static_assert(std::is_nothrow_move_constructible_v<Buffer>);
static_assert(std::is_nothrow_move_assignable_v<Buffer>);
class BadShallowMove                               // forgets to null the source pointer
{
    int* m_data{};
public:
    constexpr BadShallowMove() : m_data{ new int{ 1 } } {}
    constexpr BadShallowMove(BadShallowMove&& o) noexcept : m_data{ o.m_data } {}   // BUG
    constexpr ~BadShallowMove() { delete m_data; }
};
constexpr bool testBadShallowMove()
{
    BadShallowMove a{};
    BadShallowMove b{ std::move(a) };              // both own the same int
    return true;
}                                                  // destructors delete it twice
class LeakyMoveAssign                              // forgets to free its own buffer
{
    int* m_data{};
public:
    constexpr LeakyMoveAssign() : m_data{ new int{ 1 } } {}
    constexpr LeakyMoveAssign& operator=(LeakyMoveAssign&& o) noexcept
    {
        m_data = std::exchange(o.m_data, nullptr); // BUG: old m_data is never deleted
        return *this;
    }
    constexpr ~LeakyMoveAssign() { delete m_data; }
};
constexpr bool testLeakyMoveAssign()
{
    LeakyMoveAssign a{};
    LeakyMoveAssign b{};
    b = std::move(a);
    return true;
}
constexpr int testUseAfterMove()
{
    Buffer a{ 2 };
    Buffer b{ std::move(a) };
    return a[0];                                   // a's pointer is null now
}
// static_assert(testBadShallowMove());           // ERROR: deallocation of already deallocated storage (double delete)
// static_assert(testLeakyMoveAssign());          // ERROR: allocated storage not deallocated (leak in move assignment)
// static_assert(testUseAfterMove() == 0);        // ERROR: dereferencing a null pointer (use after move)
int main()
{
    std::cout << std::boolalpha;
    std::cout << "move construct       : " << testMoveConstruct() << '\n';
    std::cout << "move assign          : " << testMoveAssign() << '\n';
    std::cout << "swap + copy assign   : " << testSwapAndCopyAssign() << '\n';
    std::cout << "move of const copies : " << testConstMoveCopies() << '\n';
    std::cout << "perfect forwarding   : " << testForward() << '\n';
    std::cout << "move_if_noexcept     : " << testMoveIfNoexcept() << '\n';
    constexpr int ex{ exchangeDemo() };            // computed by the compiler
    std::cout << "exchange (old*100+new): " << ex << '\n';
    return 0;
}
