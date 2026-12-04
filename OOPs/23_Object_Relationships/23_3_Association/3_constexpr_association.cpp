// 23_3_Association/3_constexpr_association.cpp
// Demonstrates associations (uses-a), reflexive associations and indirect associations at compile time.
//
// - An association is usually a pointer to an otherwise unrelated object. As with aggregation
//   (23_2/3_constexpr_aggregation_and_reference_wrapper.cpp), a constexpr OBJECT can only point at
//   objects with static storage duration; inside a constexpr function any local objects can be linked.
// - Reflexive association (objects of the same type linked together, e.g. a linked list or a
//   "course prerequisite" chain) works with constexpr globals: each node's address is a constant, so a
//   whole chain can be built at compile time and walked by a constexpr function.
// - Bidirectional association (Doctor <-> Patient) inside a constexpr function: both sides keep
//   pointers to each other; the compiler checks every pointer use during the evaluation.
// - Indirect association: linking by ID or index instead of pointers. This is the most constexpr-friendly
//   form, because indices are plain integers (no lifetime or address rules).
#include <array>
#include <cstddef>
#include <iostream>
#include <string_view>
struct Course                                      // reflexive association: a course requires a course
{
    std::string_view name{};
    const Course* prerequisite{};                  // nullptr = no prerequisite
};
constexpr Course g_basics{ "Basics", nullptr };
constexpr Course g_oop{ "OOP", &g_basics };
constexpr Course g_templates{ "Templates", &g_oop };
constexpr int chainLength(const Course* c)
{
    int length{ 0 };
    for (; c; c = c->prerequisite)                 // walk the association chain
        ++length;
    return length;
}
static_assert(chainLength(&g_templates) == 3);
static_assert(g_templates.prerequisite->prerequisite->name == "Basics");
class Patient;
class Doctor                                       // bidirectional association
{
public:
    constexpr void addPatient(Patient& p);
    constexpr int patientCount() const { return m_count; }
private:
    std::array<Patient*, 4> m_patients{};
    int m_count{};
};
class Patient
{
public:
    constexpr int doctorCount() const { return m_count; }
private:
    friend class Doctor;
    constexpr void addDoctor(Doctor& d) { m_doctors[static_cast<std::size_t>(m_count++)] = &d; }
    std::array<Doctor*, 4> m_doctors{};
    int m_count{};
};
constexpr void Doctor::addPatient(Patient& p)
{
    m_patients[static_cast<std::size_t>(m_count++)] = &p;
    p.addDoctor(*this);                            // keep both directions in sync
}
constexpr bool hospital()
{
    Doctor james{};
    Doctor scott{};
    Patient dave{};
    Patient frank{};
    james.addPatient(dave);
    scott.addPatient(dave);                        // dave uses two doctors
    scott.addPatient(frank);
    return james.patientCount() == 1 && scott.patientCount() == 2
        && dave.doctorCount() == 2 && frank.doctorCount() == 1;
}
static_assert(hospital());
struct Car                                         // indirect association: by index
{
    std::string_view model{};
};
struct Driver
{
    std::string_view name{};
    std::size_t carIndex{};                        // refers to g_cars[carIndex]
};
constexpr std::array<Car, 2> g_cars{ { { "Hatchback" }, { "Sedan" } } };
constexpr std::array<Driver, 2> g_drivers{ { { "Ann", 1 }, { "Bob", 0 } } };
static_assert(g_cars[g_drivers[0].carIndex].model == "Sedan");
int main()
{
    std::cout << "Templates prerequisite chain length: " << chainLength(&g_templates) << '\n';
    std::cout << "hospital associations valid        : " << std::boolalpha << hospital() << '\n';
    for (const Driver& d : g_drivers)
        std::cout << d.name << " drives the " << g_cars[d.carIndex].model << '\n';
    return 0;
}
