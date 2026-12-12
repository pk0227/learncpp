// 21_11_Overloading_assignment_operator/3_constexpr_assignment_and_deep_copy.cpp
// Demonstrates constexpr copy assignment, and deep vs shallow copying checked at compile-time.
//
// - operator= can be constexpr (C++14). The self-assignment check (this != &other) is a valid
//   constant expression, and a defaulted operator= is implicitly constexpr when possible.
// - C++20: a class that owns heap memory can be fully constexpr (constexpr constructor, copy
//   constructor, copy assignment and destructor using new/delete), as long as everything is freed
//   before the constant evaluation ends (Chapter 19, F_Constexpr_functions Section 8).
// - Constant evaluation CHECKS the memory management: a class that only does a SHALLOW copy (the
//   implicit copy constructor copies the pointer) deletes the same memory twice when both copies
//   are destroyed. At runtime that is silent undefined behavior; at compile-time it is an error
//   ("deallocation of already deallocated storage"). So static_assert on a copy test proves a
//   class does a correct deep copy (Section 13, Rule of Three).
#include <iostream>

class DeepBuffer                                   // Rule of Three, all constexpr
{
    int* m_data{};
    int m_size{};

public:
    constexpr explicit DeepBuffer(int size) : m_data{ new int[size]{} }, m_size{ size } {}

    constexpr DeepBuffer(const DeepBuffer& other) : m_data{ new int[other.m_size] }, m_size{ other.m_size }
    {
        for (int i{ 0 }; i < m_size; ++i)
            m_data[i] = other.m_data[i];           // deep copy: new memory, copied values
    }

    constexpr DeepBuffer& operator=(const DeepBuffer& other)
    {
        if (this == &other)                        // self-assignment check (fine in constant expressions)
            return *this;
        int* fresh{ new int[other.m_size] };
        for (int i{ 0 }; i < other.m_size; ++i)
            fresh[i] = other.m_data[i];
        delete[] m_data;
        m_data = fresh;
        m_size = other.m_size;
        return *this;
    }

    constexpr ~DeepBuffer() { delete[] m_data; }
    constexpr int& operator[](int i) { return m_data[i]; }
};

class ShallowBuffer                                // only the implicit (shallow) copy constructor
{
    int* m_data{};

public:
    constexpr ShallowBuffer() : m_data{ new int{ 1 } } {}
    constexpr ~ShallowBuffer() { delete m_data; }
};

constexpr int deepCopyTest()
{
    DeepBuffer a{ 2 };
    a[0] = 5;
    DeepBuffer b{ a };       // copy constructor
    b[0] = 9;                // must not change a
    DeepBuffer c{ 1 };
    c = a;                   // copy assignment
    c = c;                   // self-assignment
    return a[0] * 100 + b[0] * 10 + c[0];          // 5, 9, 5
}

constexpr int shallowCopyTest()
{
    ShallowBuffer x{};
    ShallowBuffer y{ x };    // copies the POINTER: x and y own the same int
    return 1;                // both destructors delete it -> double delete
}

struct Plain { int v{}; };   // defaulted operator= is implicitly constexpr

constexpr int plainAssign() { Plain p{ 1 }; Plain q{ 2 }; p = q; return p.v; }

int main()
{
    static_assert(deepCopyTest() == 595);          // proves the deep copy at compile-time
    static_assert(plainAssign() == 2);
    // static_assert(shallowCopyTest() == 1);      // ERROR: non-constant condition (deallocation of already deallocated storage)

    std::cout << deepCopyTest() << ' ' << plainAssign() << '\n';
    return 0;
}
