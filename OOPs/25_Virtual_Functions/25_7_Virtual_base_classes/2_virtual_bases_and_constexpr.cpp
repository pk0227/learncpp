// 25_7_Virtual_base_classes/2_virtual_bases_and_constexpr.cpp
// Demonstrates the constexpr restriction on classes with virtual base classes.
//
// - Up to C++23, a class that has a virtual base class cannot have a constexpr constructor or a
//   constexpr destructor (GCC: "'class VPrinter' has virtual base classes"). g++ 11 wrongly accepts
//   the constexpr destructor; GCC 14 rejects both. So the diamond with virtual inheritance
//   (Scanner : virtual PoweredDevice) cannot be used in constant expressions.
//   Such a class is also never an aggregate.
// - This applies only to VIRTUAL inheritance. Virtual FUNCTIONS are fine in constexpr since C++20
//   (25_2/3_constexpr_virtual_functions.cpp), and so is ordinary multiple inheritance.
// - C++26 (note only, not available in GCC 14): P3533R2 "constexpr virtual inheritance" removes this
//   restriction, mainly so that std::ios_base and streams can become constexpr later.
// - Workarounds before C++26: avoid the diamond (composition, or non-virtual multiple inheritance
//   when the duplicated base is acceptable), or keep the compile-time part in a separate literal type.
#include <iostream>
class PoweredDevice
{
public:
    constexpr explicit PoweredDevice(int power) : m_power{ power } {}
    constexpr int power() const { return m_power; }
private:
    int m_power{};
};
class Scanner : public PoweredDevice               // NON-virtual inheritance: constexpr is fine
{
public:
    constexpr Scanner(int scanner, int power) : PoweredDevice{ power }, m_scanner{ scanner } {}
    constexpr int scanner() const { return m_scanner; }
private:
    int m_scanner{};
};
class Printer : public PoweredDevice
{
public:
    constexpr Printer(int printer, int power) : PoweredDevice{ power }, m_printer{ printer } {}
    constexpr int printer() const { return m_printer; }
private:
    int m_printer{};
};
class Copier : public Scanner, public Printer      // two PoweredDevice subobjects (no virtual base)
{
public:
    constexpr Copier(int scanner, int printer, int power)
        : Scanner{ scanner, power }, Printer{ printer, power } {}
};
constexpr Copier g_copier{ 1, 2, 3 };
static_assert(g_copier.scanner() == 1 && g_copier.printer() == 2);
static_assert(g_copier.Scanner::power() == 3);     // must say WHICH PoweredDevice (two copies)
class VScanner : virtual public PoweredDevice      // virtual base: no constexpr constructor (<= C++23)
{
public:
    VScanner(int power) : PoweredDevice{ power } {}
};
// class VPrinter : virtual public PoweredDevice { public: constexpr VPrinter() : PoweredDevice{ 1 } {} };   // ERROR: has virtual base classes (constexpr ctor)
// constexpr VScanner g_vscanner{ 5 };            // ERROR: not a literal type (virtual base, non-constexpr ctor)
int main()
{
    VScanner runtimeOnly{ 5 };                     // fine at runtime
    std::cout << "constexpr copier (non-virtual bases): " << g_copier.scanner() << ' '
              << g_copier.printer() << ' ' << g_copier.Printer::power() << '\n';
    std::cout << "virtual-base scanner at runtime     : " << runtimeOnly.power() << '\n';
    return 0;
}
