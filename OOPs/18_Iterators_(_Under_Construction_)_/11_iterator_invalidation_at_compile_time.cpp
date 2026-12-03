// 18_Iterators_(_Under_Construction_)_/11_iterator_invalidation_at_compile_time.cpp
// Demonstrates that constant evaluation turns some iterator invalidation bugs into compile errors.
//
// - C++20 std::vector can be used inside constexpr functions (Chapter 16), including push_back,
//   erase and reallocation. Feature macro: __cpp_lib_constexpr_vector >= 201907L (GCC 12+; g++ 11
//   does not have it, so this file only prints a message there).
// - At runtime, using an iterator after the vector reallocated is silent undefined behavior (it may
//   even print the "right" value). In a constant expression the compiler tracks every allocation, so
//   reading through the dangling iterator is a compile error:
//     "use of allocated storage after deallocation in a constant expression"
//   This catches both classic bugs from 6_ and 7_iterator_invalidation.cpp:
//     * keeping an iterator across push_back (reallocation)
//     * push_back inside a range-based for loop over the same vector (the cached end/begin dangle)
// - Limitation: only bugs that touch FREED memory are caught. After v.erase(v.begin()), an old
//   iterator to a later element still points into the same (live) buffer, just at a shifted element,
//   so the compiler cannot tell; it is still invalid by the standard. Always use it = v.erase(it).
// - static_assert on a test function works as a compile-time unit test for iterator code.
#include <iostream>
#include <vector>
#if defined(__cpp_lib_constexpr_vector) && __cpp_lib_constexpr_vector >= 201907L
constexpr int eraseEvensCorrectly()
{
    std::vector<int> v{ 1, 2, 3, 4, 5, 6 };
    for (auto it{ v.begin() }; it != v.end(); )
    {
        if (*it % 2 == 0)
            it = v.erase(it);                      // erase returns the next valid iterator
        else
            ++it;
    }
    int sum{ 0 };
    for (int x : v)
        sum += x;
    return sum;                                    // 1 + 3 + 5
}
static_assert(eraseEvensCorrectly() == 9);
constexpr int reacquireAfterPushBack()
{
    std::vector<int> v{ 1, 2, 3 };
    v.push_back(4);                                // may reallocate
    auto it{ v.begin() };                          // take the iterator AFTER modifying: valid
    return *it + static_cast<int>(v.size());
}
static_assert(reacquireAfterPushBack() == 5);
constexpr int reserveKeepsIterators()
{
    std::vector<int> v{};
    v.reserve(10);                                 // capacity 10: no reallocation below
    v.push_back(7);
    auto it{ v.begin() };
    v.push_back(8);                                // size 2 <= capacity: iterators stay valid
    return *it;
}
static_assert(reserveKeepsIterators() == 7);
constexpr int danglingAfterPushBack()
{
    std::vector<int> v{ 1, 2, 3 };
    auto it{ v.begin() };
    v.push_back(4);                                // reallocation frees the old buffer
    v.push_back(5);
    v.push_back(6);
    return *it;                                    // reads freed memory
}
constexpr int pushBackInRangeFor()
{
    std::vector<int> v{ 1, 2, 3 };
    for (int x : v)                                // begin/end cached before the loop
        if (x == 1)
        {
            v.push_back(9);                        // reallocation: cached iterators dangle
            v.push_back(9);
        }
    return static_cast<int>(v.size());
}
#endif
// static_assert(danglingAfterPushBack() == 1);    // ERROR: use of allocated storage after deallocation (dangling iterator)
// static_assert(pushBackInRangeFor() == 5);       // ERROR: use of allocated storage after deallocation (push_back inside range-for)
int main()
{
#if defined(__cpp_lib_constexpr_vector) && __cpp_lib_constexpr_vector >= 201907L
    constexpr int a{ eraseEvensCorrectly() };      // computed by the compiler
    constexpr int b{ reserveKeepsIterators() };
    std::cout << "erase idiom (sum of odds) : " << a << '\n';
    std::cout << "reserve keeps iterators   : " << b << '\n';
#else
    std::cout << "constexpr std::vector needs GCC 12+ (__cpp_lib_constexpr_vector >= 201907L)\n";
#endif
    return 0;
}
