// 25_4_Virtual_destructors_virtual_assignment_n_overriding_virtualization/3_constexpr_virtual_destructor.cpp
// Demonstrates virtual destructors in constant expressions (C++20).
//
// - C++20 allows constexpr destructors (P0784) and constexpr virtual functions (P1064), so a destructor
//   can be both: constexpr virtual ~Base(). With constexpr new/delete this lets you create a Derived
//   on the heap, own it through a Base*, and delete it through the Base* at compile time.
// - A defaulted destructor is constexpr automatically when it can be (C++20). So
//   "virtual ~Base() = default;" is ALREADY a constexpr virtual destructor; writing constexpr is optional
//   and documents the intent. A user-provided body needs the keyword: constexpr virtual ~Base() {}.
// - Deleting a Derived through a Base* whose destructor is NOT virtual is undefined behavior: only
//   ~Base runs. If Derived owns memory, constant evaluation reports the leak ("allocated storage has not
//   been deallocated"), so static_assert catches the missing virtual. (GCC does not diagnose the case
//   where Derived owns nothing, so do not rely on the compiler for that; just make the destructor virtual.)
// - Destruction order is the same as at runtime: ~Derived first, then ~Base. The log below proves it.
// - std::unique_ptr<Base> owning a Derived uses the same virtual destructor; constexpr since C++23
//   (22_5_std_unique_ptr/4_constexpr_unique_ptr.cpp).
// - g++ 11 bug: when the base destructor is virtual, the derived class's implicit or "= default"
//   destructor is rejected in constant evaluation ("used before its definition"). Workaround used here:
//   a user-provided "constexpr ~Derived() override {}". GCC 14 accepts the implicit one.
#include <iostream>
struct Log                                         // records destructor calls in order
{
    int calls[4]{};
    int count{};
    constexpr void add(int id) { calls[count++] = id; }
};
class Base
{
public:
    constexpr explicit Base(Log& log) : m_log{ &log } {}
    virtual ~Base() = default;                     // defaulted: constexpr automatically in C++20
    constexpr virtual int id() const { return 1; }
protected:
    Log* m_log{};
};
class Derived : public Base
{
public:
    constexpr explicit Derived(Log& log) : Base{ log }, m_data{ new int[3]{ 1, 2, 3 } } {}
    constexpr ~Derived() override                  // user-provided (also the g++ 11 workaround)
    {
        delete[] m_data;                           // frees memory allocated during constant evaluation
        m_log->add(2);
    }
    constexpr int id() const override { return m_data[0] + m_data[1] + m_data[2]; }
private:
    int* m_data{};
};
class Logged : public Base                         // logs its own destructor and the base one
{
public:
    constexpr explicit Logged(Log& log) : Base{ log } {}
    constexpr ~Logged() override { m_log->add(3); }
};
constexpr int deleteThroughBase()
{
    Log log{};
    Base* p{ new Derived{ log } };                 // owned through the base pointer
    int value{ p->id() };                          // virtual call: Derived::id -> 6
    delete p;                                      // virtual destructor: ~Derived runs, frees m_data
    return value * 10 + log.count;                 // 6*10 + 1 destructor logged
}
static_assert(deleteThroughBase() == 61);
class LoggingBase                                  // like Base, but its destructor logs too
{
public:
    constexpr explicit LoggingBase(Log& log) : m_log{ &log } {}
    constexpr virtual ~LoggingBase() { m_log->add(1); }
protected:
    Log* m_log{};
};
class LoggingDerived : public LoggingBase
{
public:
    constexpr explicit LoggingDerived(Log& log) : LoggingBase{ log } {}
    constexpr ~LoggingDerived() override { m_log->add(2); }
};
constexpr bool destructionOrder()
{
    Log log{};
    LoggingBase* p{ new LoggingDerived{ log } };
    delete p;
    return log.count == 2 && log.calls[0] == 2 && log.calls[1] == 1;   // derived first, then base
}
static_assert(destructionOrder());
constexpr int stackObjects()
{
    Log log{};
    {
        Logged a{ log };
        Derived b{ log };
    }                                              // reverse order of construction: b then a
    return log.calls[0] * 10 + log.calls[1];       // 2 then 3 -> 23
}
static_assert(stackObjects() == 23);
class NonVirtualBase                               // destructor NOT virtual
{
public:
    constexpr ~NonVirtualBase() {}
};
class Owner : public NonVirtualBase
{
public:
    constexpr Owner() : m_data{ new int{ 5 } } {}
    constexpr ~Owner() { delete m_data; }
private:
    int* m_data{};
};
constexpr bool deleteWithoutVirtual()
{
    NonVirtualBase* p{ new Owner{} };
    delete p;                                      // only ~NonVirtualBase runs: Owner's int leaks
    return true;
}
// static_assert(deleteWithoutVirtual());          // ERROR: allocated storage has not been deallocated (missing virtual destructor)
int main()
{
    constexpr int a{ deleteThroughBase() };        // computed by the compiler
    constexpr bool b{ destructionOrder() };
    constexpr int c{ stackObjects() };
    std::cout << std::boolalpha;
    std::cout << "delete through Base* (id*10+dtors): " << a << '\n';
    std::cout << "~Derived before ~Base             : " << b << '\n';
    std::cout << "stack destruction order           : " << c << '\n';
    return 0;
}
