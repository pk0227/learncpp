// 23_1_Composition/2_constexpr_composition.cpp
// Demonstrates composition (has-a, the whole manages the part) in constant expressions.
//
// - A class composed of member objects is a literal type if all its members are literal types and it
//   has a constexpr constructor (or is an aggregate). Then the whole object, parts included, can be
//   created at compile time: constexpr Creature c{ "orc", { 4, 7 } };
// - The member functions that forward to the parts (moveTo, location) can be constexpr, so code that
//   changes the parts can run inside a constexpr function.
// - Composition with a heap-allocated part (the whole news and deletes the part) is also possible
//   at compile time since C++20 (constexpr new/delete and constexpr destructors, Chapter 19). The
//   part must be freed before the constant evaluation ends, which a correct composition does in its
//   destructor. Its copy constructor must deep-copy the part (Rule of Three, Chapter 21).
// - Constant evaluation checks the "whole manages the part's lifetime" rule: a whole that forgets to
//   delete its heap part is a compile error ("allocated storage has not been deallocated").
#include <iostream>
#include <string_view>
class Point2D                                      // the part
{
public:
    constexpr Point2D(int x, int y) : m_x{ x }, m_y{ y } {}
    constexpr void setPoint(int x, int y) { m_x = x; m_y = y; }
    constexpr int x() const { return m_x; }
    constexpr int y() const { return m_y; }
private:
    int m_x{};
    int m_y{};
};
class Creature                                     // the whole: owns its Point2D by value
{
public:
    constexpr Creature(std::string_view name, const Point2D& location) : m_name{ name }, m_location{ location } {}
    constexpr void moveTo(int x, int y) { m_location.setPoint(x, y); }   // forwards to the part
    constexpr const Point2D& location() const { return m_location; }
    constexpr std::string_view name() const { return m_name; }
private:
    std::string_view m_name{};                     // points at a string literal (static storage)
    Point2D m_location;
};
constexpr Creature g_orc{ "orc", { 4, 7 } };       // whole and part created at compile time
static_assert(g_orc.location().x() == 4 && g_orc.name() == "orc");
constexpr Point2D movedLocation()
{
    Creature c{ "elf", { 0, 0 } };
    c.moveTo(3, 9);                                // modifying the part through the whole
    return c.location();                           // copy of the part outlives the whole: fine
}
static_assert(movedLocation().y() == 9);
class Inventory                                    // composition with a heap-allocated part (C++20)
{
public:
    constexpr explicit Inventory(int slots) : m_items{ new int[slots]{} }, m_slots{ slots } {}
    constexpr Inventory(const Inventory& other) : m_items{ new int[other.m_slots] }, m_slots{ other.m_slots }
    {
        for (int i{ 0 }; i < m_slots; ++i)
            m_items[i] = other.m_items[i];         // deep copy: each whole owns its own part
    }
    Inventory& operator=(const Inventory&) = delete;   // keep the example short
    constexpr ~Inventory() { delete[] m_items; }   // the whole destroys the part
    constexpr void set(int slot, int item) { m_items[slot] = item; }
    constexpr int get(int slot) const { return m_items[slot]; }
private:
    int* m_items{};
    int m_slots{};
};
constexpr int inventoryTest()
{
    Inventory a{ 3 };
    a.set(0, 42);
    Inventory b{ a };                              // deep copy
    b.set(0, 7);                                   // does not affect a
    return a.get(0) * 10 + b.get(0);               // 420 + 7
}
static_assert(inventoryTest() == 427);
class LeakyWhole                                   // forgets to manage its part
{
public:
    constexpr LeakyWhole() : m_part{ new int{ 1 } } {}
    constexpr int part() const { return *m_part; }
private:
    int* m_part{};                                 // no destructor: the part is never deleted
};
constexpr int leakyTest() { LeakyWhole w{}; return w.part(); }
// static_assert(leakyTest() == 1);                // ERROR: allocated storage has not been deallocated (whole does not manage its part)
int main()
{
    std::cout << g_orc.name() << " is at (" << g_orc.location().x() << ", " << g_orc.location().y() << ")\n";
    constexpr Point2D moved{ movedLocation() };    // computed by the compiler
    std::cout << "moved elf location : (" << moved.x() << ", " << moved.y() << ")\n";
    std::cout << "inventory deep copy: " << inventoryTest() << '\n';
    return 0;
}
