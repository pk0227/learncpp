// 15_4_Introduction_to_destructors/2_constexpr_destructor.cpp
// Demonstrates constexpr destructors (C++20): RAII at compile-time.
//
// - Before C++20, a class with a user-written destructor was never a literal type, so it could
//   not be used in constant evaluation at all.
// - C++20 allows "constexpr ~T()". The destructor then runs during constant evaluation, just like
//   at runtime. This is what lets std::vector, std::string (C++20) and std::unique_ptr (C++23)
//   work inside constexpr functions: their destructors free the compile-time heap memory.
// - A compiler-generated (or "= default") destructor is constexpr automatically when every
//   member and base destructor is constexpr.
// - A constexpr destructor may only call constexpr destructors of members and bases. Declaring
//   it is allowed if a member's destructor is not constexpr (C++23 relaxed this), but using the
//   object in a constant evaluation then fails.
// - A class with a VIRTUAL base class cannot have a constexpr destructor (GCC 14 reports
//   "has virtual base classes"; g++ 11 misses this error).
// - Typical pairing: transient allocation (F_Constexpr_functions, Section 8). The destructor's
//   delete[] is what frees the memory before the evaluation ends.
#include <iostream>

class Buffer
{
    int* m_data{};
    int m_size{};

public:
    constexpr explicit Buffer(int size) : m_data{ new int[size]{} }, m_size{ size } {}
    constexpr ~Buffer() { delete[] m_data; }          // runs at compile-time too
    Buffer(const Buffer&) = delete;                   // keep the example simple: no copies
    Buffer& operator=(const Buffer&) = delete;

    constexpr int& operator[](int i) { return m_data[i]; }
    constexpr int size() const { return m_size; }
};

constexpr int sumOfIndices(int n)
{
    Buffer buf{ n };                 // compile-time "heap" allocation in the constructor
    for (int i{ 0 }; i < buf.size(); ++i)
        buf[i] = i;
    int sum{ 0 };
    for (int i{ 0 }; i < buf.size(); ++i)
        sum += buf[i];
    return sum;                      // ~Buffer() runs here and frees the memory: transient -> OK
}

struct Trivial { int x{}; };                          // implicit destructor: trivial, constexpr
struct HoldsConstexprDtor { Trivial t; };             // implicit destructor: constexpr automatically

struct NonConstexprDtor { ~NonConstexprDtor() {} };
struct Holder
{
    NonConstexprDtor m;
    // constexpr ~Holder() {}        // g++ 11: ERROR "call to non-'constexpr' function"; C++23 allows
                                     // declaring it, but constant evaluation of a Holder still fails
};

int main()
{
    static_assert(sumOfIndices(5) == 10);             // 0+1+2+3+4, all at compile-time
    constexpr HoldsConstexprDtor h{};
    (void)h;
    // constexpr Holder bad{};       // ERROR: the type 'const Holder' of 'constexpr' variable 'bad' is not literal

    std::cout << "runtime: " << sumOfIndices(100) << '\n';   // same class, used at runtime
    return 0;
}
