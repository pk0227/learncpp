// 23_4_Container_classes/constexpr_container_classes.cpp
// Demonstrates writing your own container classes that work at compile time.
//
// - A fixed-capacity VALUE container (storage is a member array, like std::array plus a size) works in
//   constant expressions since C++14/17: insert, remove, size, clear, sort and element access can all be
//   constexpr. Because it never allocates, a FixedVector can even be a constexpr variable.
// - A dynamically resizing container (like the chapter's IntArray, owning a new[] buffer) works inside
//   constexpr functions since C++20 (constexpr new/delete and destructors, Chapter 19). Its buffer must
//   be freed before the evaluation ends, so such a container cannot be a constexpr variable (the same
//   rule as std::vector, Chapter 16).
// - Constant evaluation checks the container code itself:
//     * out-of-bounds access in operator[] -> "array subscript value ... is outside the bounds"
//     * forgetting delete[] in resize()    -> "allocated storage has not been deallocated"
//   so static_assert(testFn()) is a compile-time unit test for a container class.
// - A list constructor (std::initializer_list) can be constexpr too (23_5/3_constexpr_initializer_list.cpp).
#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <utility>
template <typename T, std::size_t Capacity>
class FixedVector                                  // value container with fixed capacity
{
public:
    constexpr FixedVector() = default;
    constexpr FixedVector(std::initializer_list<T> list)
    {
        for (const T& value : list)
            push_back(value);
    }
    constexpr void push_back(const T& value)
    {
        assert(m_size < Capacity);                 // assert is allowed in constexpr when it passes
        m_data[m_size++] = value;
    }
    constexpr void erase(std::size_t index)        // remove: shift the later elements down
    {
        for (std::size_t i{ index }; i + 1 < m_size; ++i)
            m_data[i] = m_data[i + 1];
        --m_size;
    }
    constexpr void clear() { m_size = 0; }
    constexpr std::size_t size() const { return m_size; }
    constexpr T& operator[](std::size_t i) { return m_data[i]; }
    constexpr const T& operator[](std::size_t i) const { return m_data[i]; }
    constexpr void sort()                          // simple insertion sort
    {
        for (std::size_t i{ 1 }; i < m_size; ++i)
            for (std::size_t j{ i }; j > 0 && m_data[j] < m_data[j - 1]; --j)
                std::swap(m_data[j], m_data[j - 1]);
    }
private:
    T m_data[Capacity]{};
    std::size_t m_size{};
};
constexpr FixedVector<int, 8> makeSorted()
{
    FixedVector<int, 8> v{ 5, 2, 9, 1 };
    v.push_back(7);
    v.erase(0);                                    // removes the 5
    v.sort();                                      // 1 2 7 9
    return v;
}
constexpr FixedVector<int, 8> g_sorted{ makeSorted() };   // a constexpr container variable
static_assert(g_sorted.size() == 4 && g_sorted[0] == 1 && g_sorted[3] == 9);
class IntArray                                     // dynamically resizing value container (C++20)
{
public:
    constexpr explicit IntArray(int length) : m_data{ length > 0 ? new int[length]{} : nullptr }, m_length{ length } {}
    IntArray(const IntArray&) = delete;            // copying omitted to keep the example short
    IntArray& operator=(const IntArray&) = delete;
    constexpr ~IntArray() { delete[] m_data; }
    constexpr void resize(int newLength)           // keeps existing elements
    {
        int* data{ new int[newLength]{} };
        for (int i{ 0 }; i < m_length && i < newLength; ++i)
            data[i] = m_data[i];
        delete[] m_data;                           // free the old buffer
        m_data = data;
        m_length = newLength;
    }
    constexpr void insertBefore(int value, int index)
    {
        resize(m_length + 1);
        for (int i{ m_length - 1 }; i > index; --i)
            m_data[i] = m_data[i - 1];
        m_data[index] = value;
    }
    constexpr int& operator[](int i) { return m_data[i]; }
    constexpr int length() const { return m_length; }
private:
    int* m_data{};
    int m_length{};
};
constexpr int intArrayTest()
{
    IntArray a{ 3 };
    a[0] = 10;
    a[1] = 20;
    a[2] = 30;
    a.insertBefore(15, 1);                         // 10 15 20 30
    a.resize(2);                                   // 10 15
    return a[0] + a[1] + a.length();               // 10 + 15 + 2
}
static_assert(intArrayTest() == 27);
class LeakyArray                                   // resize forgets to delete the old buffer
{
public:
    constexpr LeakyArray() : m_data{ new int[1]{} } {}
    constexpr ~LeakyArray() { delete[] m_data; }
    constexpr void resize(int n) { m_data = new int[n]{}; }   // BUG: old m_data leaks
private:
    int* m_data{};
};
constexpr int leakyTest() { LeakyArray a{}; a.resize(4); return 1; }
constexpr int outOfBounds() { FixedVector<int, 2> v{ 1, 2 }; return v[2]; }
// static_assert(leakyTest() == 1);                // ERROR: allocated storage has not been deallocated (resize leak)
// static_assert(outOfBounds() == 0);              // ERROR: array subscript value '2' is outside the bounds
int main()
{
    std::cout << "compile-time sorted FixedVector: ";
    for (std::size_t i{ 0 }; i < g_sorted.size(); ++i)
        std::cout << g_sorted[i] << ' ';
    std::cout << "\nIntArray test (compile time)   : " << intArrayTest() << '\n';
    IntArray runtime{ 2 };                         // the same class at runtime
    runtime.insertBefore(5, 0);
    std::cout << "runtime IntArray length        : " << runtime.length() << '\n';
    return 0;
}
