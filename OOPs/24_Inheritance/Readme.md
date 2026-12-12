# Chapter 24: Inheritance

In object-oriented programming, **inheritance** allows a class to acquire the properties, member variables, and behaviors of an existing class, and then extend, specialize, or refine them. Inheritance models an **"is-a"** relationship between classes (e.g. a `Car` *is-a* `Vehicle`), enabling powerful code reuse, modular class hierarchies, and simplified system maintenance.

---

### Table of Contents
1. [1 — Introduction to Inheritance](#1--introduction-to-inheritance)
2. [2 — Basic Inheritance in C++](#2--basic-inheritance-in-c)
3. [3 — Order of Construction of Derived Classes](#3--order-of-construction-of-derived-classes)
4. [4 — Constructors and Initialization of Derived Classes](#4--constructors-and-initialization-of-derived-classes)
5. [5 — Inheritance and Access Specifiers](#5--inheritance-and-access-specifiers)
6. [6 — Adding New Functionality to a Derived Class](#6--adding-new-functionality-to-a-derived-class)
7. [7 — Calling Inherited Functions and Overriding Behavior](#7--calling-inherited-functions-and-overriding-behavior)
8. [8 — Hiding Inherited Functionality](#8--hiding-inherited-functionality)
9. [9 — Multiple Inheritance](#9--multiple-inheritance)

---

## 1 — Introduction to Inheritance

Inheritance involves creating new objects by directly acquiring the attributes and behaviors of existing objects, and then extending or specializing them.

Rather than re-implementing shared logic across disparate classes, inheritance establishes a hierarchical taxonomy where common state and functionality reside in high-level base abstractions, while derived types introduce domain-specific specializations.

---

## 2 — Basic Inheritance in C++

Inheritance in C++ takes place between classes. In an inheritance **("is-a")** relationship:
- The class being inherited from is called the **parent class**, **base class**, or **superclass**.
- The class doing the inheriting is called the **child class**, **derived class**, or **subclass**.

To inherit from a base class, use a colon (`:`), the inheritance access specifier (`public`, `protected`, or `private`), and the name of the base class:

```cpp
class Person
{
public:
    std::string m_name{};
    int m_age{};
};

// Employee is-a Person: publicly inherits all members of Person
class Employee : public Person
{
public:
    double m_hourlySalary{};
    long m_employeeID{};
};
```

### Inheritance Chains

It is possible to inherit from a class that is itself derived from another class, forming an **inheritance chain**:

```cpp
class Supervisor : public Employee
{
public:
    long m_overseesIDs[5]{};
};
```

In this hierarchy, `Supervisor` inherits all members from both `Employee` and `Person`. General properties (`name`, `age`) reside at the top of the tree, while specific specializations (`hourlySalary`, `overseesIDs`) are added progressively at lower levels.

### Why is Inheritance Useful?

1. **Avoids redundant code**: Common fields and member functions do not need to be duplicated across multiple classes.
2. **Automatic propagation of bug fixes and enhancements**: When a base class member function is updated, refined, or patched, all classes derived from it automatically receive those updates.
3. **Natural real-world modeling**: Accurately reflects real-world domain taxonomies and classifications.

### 📁 Code Examples for Section 2
- [`24_2_Constructors_n_initialization_of_derived_classes/1_initialization_of_classes_in_inheritance.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_2_Constructors_n_initialization_of_derived_classes/1_initialization_of_classes_in_inheritance.cpp): Basic inheritance setup demonstrating how a derived class receives base class members.
- [`24_2_Constructors_n_initialization_of_derived_classes/2_inheritance_chain.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_2_Constructors_n_initialization_of_derived_classes/2_inheritance_chain.cpp): Demonstrates a multi-tier inheritance chain (`A` -> `B` -> `C`) passing data up the hierarchy.

---

## 3 — Order of Construction of Derived Classes

Because a derived class inherits functions and variables from its base class, one might assume that the members of `Base` are copied into `Derived`. However, this is not the case. Instead, an instance of `Derived` is internally structured as a **two-part object**:
1. One part **`Base`**
2. One part **`Derived`**

```
┌──────────────────────────────────────┐
│        Derived Class Instance        │
│  ┌────────────────────────────────┐  │
│  │   Base Subobject Portion       │  │  <--- Constructed FIRST
│  └────────────────────────────────┘  │
│  ┌────────────────────────────────┐  │
│  │   Derived Subobject Portion    │  │  <--- Constructed SECOND
│  └────────────────────────────────┘  │
└──────────────────────────────────────┘
```

### Construction Happens in Phases (Top-Down)

When C++ constructs a derived object, it does so in phases:
1. The **most-base class** (at the very top of the inheritance tree) is constructed first.
2. Each child class is constructed in order down the tree.
3. The **most-derived class** (at the bottom of the inheritance tree) is constructed last.

```cpp
class Base
{
public:
    Base() { std::cout << "Base constructed\n"; }
};

class Derived : public Base
{
public:
    Derived() { std::cout << "Derived constructed\n"; }
};

Derived d;
// Output:
// Base constructed
// Derived constructed
```

### Why Does C++ Construct from the Base Down?

The derived class often references, manipulates, and relies upon variables and member functions inherited from the base class, but the base class knows nothing about the derived class. Instantiating the base class first ensures all base members and invariants are **fully initialized and ready for use** by the time the derived constructor body executes.

### Order of Construction at Compile Time (`constexpr`)

The order is the same during constant evaluation. With `constexpr` constructors (C++11/14) and `constexpr` destructors (C++20) that log into an array, `static_assert` proves it:

```cpp
constexpr Log g_log{ runChain() };   // creates and destroys a C (C : B : A)
static_assert(g_log.events[0] == 'A' && g_log.events[2] == 'C');   // base first
static_assert(g_log.events[3] == 'c' && g_log.events[5] == 'a');   // reverse order
```

### 📁 Code Examples for Section 3
- [`24_1_Order_of_construction_of_derived_classes/1_order_of_constructors.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_1_Order_of_construction_of_derived_classes/1_order_of_constructors.cpp): Demonstrates the step-by-step phased execution order of base and derived constructors.
- [`24_1_Order_of_construction_of_derived_classes/2_constexpr_order_of_construction.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_1_Order_of_construction_of_derived_classes/2_constexpr_order_of_construction.cpp): Proves construction (base first) and destruction (reverse) order of an inheritance chain with `static_assert`, using `constexpr` constructors and C++20 `constexpr` destructors.

---

## 4 — Constructors and Initialization of Derived Classes

Before a derived class constructor body can execute, the base class constructor is called first. The base constructor sets up the base portion of the object, control returns to the derived constructor, and the derived constructor initializes its own members.

### Why Derived Member Initializer Lists Cannot Directly Initialize Base Members

C++ **strictly prevents** derived classes from directly initializing inherited base member variables in the derived constructor's member initializer list:

```cpp
class Base
{
public:
    int m_id{};
};

class Derived : public Base
{
public:
    // COMPILE ERROR: m_id does not belong directly to Derived!
    // Derived(int id) : m_id{id} {} 
};
```

#### Why Does C++ Enforce This Rule?
The answer relates to **`const` and reference members**:
- If a base class member is `const`, it must be initialized at the exact moment of creation inside the base constructor.
- If derived classes were permitted to initialize inherited members in their own member initializer lists, the base constructor would initialize the `const` member, and then the derived member initializer list would re-initialize it, altering a constant value!
- By restricting initialization of member variables exclusively to the constructor of the class where they are declared, C++ guarantees that **all variables are initialized exactly once**.

### Explicitly Selecting a Base Class Constructor

To initialize base class members with specific values, **explicitly call the desired base class constructor** in the derived class's member initializer list:

```cpp
class Base
{
    int m_id{};
public:
    Base(int id = 0) : m_id{id} {}
};

class Derived : public Base
{
    double m_cost{};
public:
    // Explicitly delegates base initialization to Base(int):
    Derived(double cost = 0.0, int id = 0)
        : Base{id}       // Call Base constructor
        , m_cost{cost}   // Initialize Derived member
    {
    }
};
```

> [!NOTE]
> It does not matter where in the derived member initializer list the base constructor call appears—the base constructor **will always execute first** before any derived member initializers.

### Constructors in Inheritance Chains

Constructors can only directly invoke constructors of their **immediate parent class**. For instance, in an inheritance chain `A` -> `B` -> `C`:
- The `C` constructor cannot call `A` directly.
- `C` calls the `B` constructor, which in turn calls the `A` constructor.

### Destruction Order (Bottom-Up)

When a derived object is destroyed, destructors execute in the **exact reverse order of construction**:
1. Most-derived destructor runs first (`C`).
2. Immediate parent destructor runs next (`B`).
3. Most-base destructor runs last (`A`).

```
Construction:  Base  ───>  Derived
Destruction:   Base  <───  Derived
```

> [!WARNING]
> If a base class is intended to be used polymorphically (has virtual member functions), **its destructor must also be declared `virtual`**! Otherwise, deleting a derived object via a base class pointer causes **undefined behavior** because the derived destructor will never execute.

### Inheriting Constructors (C++11)

When a derived class has no member variables of its own (or when all its member variables have default member initializers), writing boilerplate constructors just to forward arguments to base constructors is tedious:

```cpp
class Derived : public Base
{
public:
    // C++11 Inheriting constructors:
    using Base::Base; // Makes all Base constructors available to construct Derived!
};
```

- Inherited constructors initialize base subobjects via the chosen base constructor.
- Any derived class member variables receive their **default member initializers**.
- Default, copy, and move constructors are not inherited; they are generated or handled according to standard class rules.
- If Derived defines a custom constructor with the exact same signature as a Base constructor, the Derived version takes precedence.

### `constexpr` Constructors in Derived Classes

- A derived `constexpr` constructor calls its base constructor in the member initializer list, as usual. That base constructor must be `constexpr` too, and every base must be a literal type, or no `constexpr` object can be made.
  - **C++20 and earlier:** a `constexpr` constructor calling a non-`constexpr` base constructor is an error at its definition (*"call to non-constexpr function"*).
  - **C++23** (P2448): the definition is allowed, but a `constexpr` object still cannot be created with it.
- Inherited constructors (`using Base::Base;`) keep the base constructor's `constexpr` and `explicit` properties. Derived members get their default member initializers.

#### Aggregates with Base Classes (C++17)

A class with public, non-virtual bases and no user-declared constructors or virtual functions is still an **aggregate**. The base is initialized first:

```cpp
struct Point2D { int x{}; int y{}; };
struct Point3D : Point2D { int z{}; };

constexpr Point3D p1{ { 1, 2 }, 3 };   // base, then own members
constexpr Point3D p2{ 1, 2, 3 };       // brace elision
constexpr Point3D p3{ .z = 3 };        // C++20 designated: own members only, base value-initialized
// constexpr Point3D bad{ .x = 1, .z = 3 };   // error: "has no non-static data member named 'x'"
```

### 📁 Code Examples for Section 4
- [`24_2_Constructors_n_initialization_of_derived_classes/1_initialization_of_classes_in_inheritance.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_2_Constructors_n_initialization_of_derived_classes/1_initialization_of_classes_in_inheritance.cpp): Demonstrates initializing base class members by explicitly invoking base constructors in the derived member initializer list.
- [`24_2_Constructors_n_initialization_of_derived_classes/2_inheritance_chain.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_2_Constructors_n_initialization_of_derived_classes/2_inheritance_chain.cpp): Demonstrates multi-level constructor cascading across an inheritance chain and verifies destruction order.
- [`24_2_Constructors_n_initialization_of_derived_classes/3_inheriting_constructors.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_2_Constructors_n_initialization_of_derived_classes/3_inheriting_constructors.cpp): Demonstrates C++11 inheriting constructors using `using Base::Base;`, eliminating boilerplate forwarding constructors.
- [`24_2_Constructors_n_initialization_of_derived_classes/4_constexpr_derived_constructors.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_2_Constructors_n_initialization_of_derived_classes/4_constexpr_derived_constructors.cpp): `constexpr` constructors through an inheritance chain, `constexpr` inherited constructors, C++17 aggregates with a base class and the designated-initializer limit, and the errors for a non-`constexpr` base constructor.

---

## 5 — Inheritance and Access Specifiers

Private members can only be accessed by member functions of the same class or friends. This means derived classes **cannot access private members of the base class directly**.

### The `protected` Access Specifier
The `protected` access specifier allows the members declared under it to be accessed by:
- The **class’s own member functions**.
- Its **friends**.
- Its **derived classes**.

However, protected members are **not accessible from outside the class** (e.g. from `main()` or non-member functions).

### When Should You Use the `protected` Access Specifier?
In general, it’s better to make your members private if you can, and only use `protected` when derived classes are planned and the cost to build and maintain an interface to those private members is too high.

> [!TIP]
> **Favor private members over protected members**. Private members ensure strict encapsulation. When members are protected, any derived class can directly mutate base state, increasing coupling and making future modifications to base class internals much harder to maintain.

### Different Kinds of Inheritance, and Their Impact on Access
When members are inherited, the access specifier for an inherited member may be changed (in the derived class only) depending on the type of inheritance used. Put another way, members that were public or protected in the base class may change access specifiers in the derived class.

If we do not choose an inheritance type, **C++ defaults to private inheritance** for classes (`class Derived : Base`), and **public inheritance** for structs.

#### Fundamental Rules of Inheritance Access:
Keep in mind the following three rules as we analyze inheritance modes:
1. **A class can always access its own (non-inherited) members**.
2. **The public accesses members of a class based on the access specifiers of the class it is accessing**.
3. **A derived class accesses inherited members based on the access specifier inherited from the parent class**. This varies depending on the access specifier and type of inheritance used.

```cpp
class Derived1 : public Base    { /* ... */ }; // Public inheritance
class Derived2 : protected Base { /* ... */ }; // Protected inheritance
class Derived3 : private Base   { /* ... */ }; // Private inheritance
```

### Access Level Transformation Matrix

| Access Specifier in Base Class | Inherited Publicly (`public Base`) | Inherited Privately (`private Base`) | Inherited Protectedly (`protected Base`) |
|---|:---:|:---:|:---:|
| **Public** | **Public** | **Private** | **Protected** |
| **Protected** | **Protected** | **Private** | **Protected** |
| **Private** | *Inaccessible* | *Inaccessible* | *Inaccessible* |

### Detailed Breakdown of Inheritance Modes
1. **Public Inheritance**:
   - When you inherit a base class publicly, inherited public members stay public, and inherited protected members stay protected. Inherited private members, which were inaccessible because they were private in the base class, stay inaccessible.
   - Represents an authentic "is-a" relationship.
   - **Best Practice**: Use public inheritance unless you have a specific, documented reason to do otherwise.
2. **Protected Inheritance**:
   - Protected inheritance is the least common method of inheritance. It is almost never used, except in very particular cases.
   - With protected inheritance, public and protected members become protected in the derived class, and private members stay inaccessible.
3. **Private Inheritance**:
   - With private inheritance, all members from the base class are inherited as private. Protected and public members become private, and private members stay inaccessible.
   - Useful when the derived class has no obvious "is-a" relationship to the base class, but uses the base class internally for implementation ("implemented-in-terms-of"). In such cases, we do not want the public interface of the base class exposed through derived objects.

### Final Summary
- **First**: A class (and friends) can always access its own non-inherited members. The access specifiers only affect whether outsiders and derived classes can access those members.
- **Second**: When derived classes inherit members, those members may change access specifiers in the derived class. This does not affect the derived class's own (non-inherited) members (which have their own access specifiers). It only affects whether outsiders and classes derived from the derived class can access those inherited members.

### 📁 Code Examples for Section 5
- [`24_3_Inheritance_n_access_specifiers/1_public_inheritance.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_3_Inheritance_n_access_specifiers/1_public_inheritance.cpp): Demonstrates access levels under public inheritance.
- [`24_3_Inheritance_n_access_specifiers/2_protected_inheritance.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_3_Inheritance_n_access_specifiers/2_protected_inheritance.cpp): Demonstrates access levels under protected inheritance.
- [`24_3_Inheritance_n_access_specifiers/3_private_inheritance.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_3_Inheritance_n_access_specifiers/3_private_inheritance.cpp): Demonstrates access levels under private inheritance.
- [`24_3_Inheritance_n_access_specifiers/4_inheritance_example.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_3_Inheritance_n_access_specifiers/4_inheritance_example.cpp): Comprehensive comparative example contrasting member accessibility across various inheritance configurations.

---

## 6 — Adding New Functionality to a Derived Class

Derived classes can define new member variables and member functions beyond what is inherited from the base class:

```cpp
class Base
{
public:
    void print() { std::cout << "Base\n"; }
};

class Derived : public Base
{
public:
    void display() { std::cout << "Derived extension\n"; }
};
```

Because `Derived` *is-a* `Base`, an instance of `Derived` has access to both `print()` and `display()`. However, `Base` has **no access to anything in `Derived`**. Inheritance is strictly **unidirectional**: base knows nothing about derived.

---

## 7 — Calling Inherited Functions and Overriding Behavior

When a member function is called on a derived object:
1. The compiler first searches for that function name in the **derived class**.
2. If at least one function with that name exists in the derived class, **name lookup stops immediately** in the derived class! The compiler then performs overload resolution among the functions found in the derived class.
3. If no function with that name is found, the compiler walks up the inheritance chain to the base class and repeats the search.

```cpp
class Base
{
public:
    void identify() { std::cout << "I am a Base\n"; }
};

class Derived : public Base
{
public:
    void identify() { std::cout << "I am a Derived\n"; } // Redefines identify()
};
```

### Calling Base Functions from Derived Class Using Scope Resolution (`::`)

If a derived function needs to execute the base class implementation of a redefined function, use the **scope resolution operator** (`Base::`):

```cpp
void Derived::identify()
{
    Base::identify(); // Calls base class implementation
    std::cout << "I am also a Derived\n";
}
```

> [!CAUTION]
> If you omit the `Base::` qualifier and simply write `identify();` inside `Derived::identify()`, the function will recursively call itself, resulting in **infinite recursion and a stack overflow crash**!

### Calling Friend Functions of Base Classes from Derived Classes

Friend functions are **not member functions** of the class, so they are not inherited, and they cannot be called using `Base::operator<<`.

To call a base class friend function from a derived class friend function:
- **Solution**: Upcast the derived object reference to a base class reference using **`static_cast<const Base&>(derived_object)`**:

```cpp
class Base
{
public:
    friend std::ostream& operator<<(std::ostream& out, const Base& b)
    {
        out << "In Base";
        return out;
    }
};

class Derived : public Base
{
public:
    friend std::ostream& operator<<(std::ostream& out, const Derived& d)
    {
        out << "In Derived: ";
        // Upcast d to const Base& so Base::operator<< is selected!
        out << static_cast<const Base&>(d);
        return out;
    }
};
```

### Overload Resolution Across Inheritance Boundaries

> [!WARNING]
> In C++, **name lookup occurs before overload resolution**.
> If a derived class defines any function with the same name as a base class function, it **hides all overloads** of that function in the base class, even if the base overloads have different parameter lists!

```cpp
class Base
{
public:
    void print(int x)    { std::cout << "Base: " << x << '\n'; }
    void print(double d) { std::cout << "Base: " << d << '\n'; }
};

class Derived : public Base
{
public:
    void print(double d) { std::cout << "Derived: " << d << '\n'; }
};

Derived d;
// d.print(5); // Calls Derived::print(double)! The int overload in Base is HIDDEN!
```

To make all base class overloads visible in the derived class, use a **`using` declaration**:
```cpp
class Derived : public Base
{
public:
    using Base::print; // Brings all Base::print overloads into Derived scope!
    void print(double d) { std::cout << "Derived: " << d << '\n'; }
};
```

### Proving Lookup Rules with `constexpr`

Name lookup, hiding and overload resolution happen at compile time, so `constexpr` functions that return "which function ran" let `static_assert` document them:

```cpp
static_assert(Hiding{}.print(5) == 3);         // Derived::print(double) hides Base::print(int)
static_assert(Hiding{}.Base::print(5) == 1);   // qualified call finds the base overload
static_assert(Unhiding{}.print(5) == 1);       // using Base::print; brings it back
static_assert(describe(Extending{}) == 101);   // base friend reached via static_cast<const Base&>
```

- A derived `= delete` function or a member made private with a using-declaration ([Section 8](#8--hiding-inherited-functionality)) is rejected at compile time, but the base version is still reachable through `Base::` or a `Base&`.

### 📁 Code Examples for Section 7
- [`24_4_Calling_inherited_functions_n_overriding_behavior/1_calling_base_class_function.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_4_Calling_inherited_functions_n_overriding_behavior/1_calling_base_class_function.cpp): Demonstrates directly invoking inherited base member functions on derived objects.
- [`24_4_Calling_inherited_functions_n_overriding_behavior/2_calling_base_class_function.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_4_Calling_inherited_functions_n_overriding_behavior/2_calling_base_class_function.cpp): Demonstrates redefining a member function in a derived class.
- [`24_4_Calling_inherited_functions_n_overriding_behavior/3_calling_base_class_function_from_Derived_function.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_4_Calling_inherited_functions_n_overriding_behavior/3_calling_base_class_function_from_Derived_function.cpp): Demonstrates using `Base::function()` to prevent recursive self-calling.
- [`24_4_Calling_inherited_functions_n_overriding_behavior/4_scope_operator_does_not_call_friend_of_base_from_Derived.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_4_Calling_inherited_functions_n_overriding_behavior/4_scope_operator_does_not_call_friend_of_base_from_Derived.cpp): Demonstrates invoking base class friend `operator<<` by upcasting derived objects with `static_cast<const Base&>(ref)`.
- [`24_4_Calling_inherited_functions_n_overriding_behavior/5_overload_resolution_in_derived.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_4_Calling_inherited_functions_n_overriding_behavior/5_overload_resolution_in_derived.cpp): Illustrates how derived class functions hide base class overloads during name lookup.
- [`24_4_Calling_inherited_functions_n_overriding_behavior/6_overload_resolution_in_derived.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_4_Calling_inherited_functions_n_overriding_behavior/6_overload_resolution_in_derived.cpp): Explores compiler resolution choices when base and derived share function names.
- [`24_4_Calling_inherited_functions_n_overriding_behavior/7_overload_resolution_in_derived.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_4_Calling_inherited_functions_n_overriding_behavior/7_overload_resolution_in_derived.cpp): Demonstrates bringing hidden base overloads back into scope using `using Base::function;`.
- [`24_4_Calling_inherited_functions_n_overriding_behavior/8_constexpr_name_hiding_and_base_calls.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_4_Calling_inherited_functions_n_overriding_behavior/8_constexpr_name_hiding_and_base_calls.cpp): Name hiding, `using Base::print`, `Base::` calls, base friends via upcast, deleted and access-changed members, all checked with `static_assert`.

---

## 8 — Hiding Inherited Functionality

### Changing an Inherited Member's Access Level

You can alter the access specifier of an inherited member in the derived class using a **`using` declaration**:

```cpp
class Base
{
protected:
    int m_value{};
};

class Derived : public Base
{
public:
    // Exposes m_value publicly in Derived!
    using Base::m_value; 
};
```

> [!IMPORTANT]
> You can **only change the access specifier of members the derived class would normally be able to access**. You cannot change a `private` base member into a `protected` or `public` member, because derived classes cannot access private base members in the first place.

### Hiding Functionality in Derived Classes

Base functionality can be hidden in derived classes by placing a `using` declaration in the `private:` section of the derived class:

```cpp
class Base
{
public:
    void print() { std::cout << "Base\n"; }
};

class Derived : public Base
{
private:
    using Base::print; // Hide print() through Derived!
};

Derived d;
// d.print(); // Compile ERROR: print() is private in Derived!
```

#### Subverting Hidden Functionality via Upcasting

> [!CAUTION]
> Making a public base member private in a derived class **does not truly secure the member**!
> The member is still public in the base class. Anyone can easily bypass the derived class's private encapsulation simply by casting to a base class reference:
> ```cpp
> static_cast<Base&>(d).print(); // Bypasses Derived access control completely!
> ```

### Deleting Functions in Derived Classes

You can also explicitly mark inherited member functions as deleted using **`= delete`**:

```cpp
class Derived : public Base
{
public:
    void print() = delete; // Cannot be called on Derived
};

Derived d;
// d.print(); // Compile error: use of deleted function
static_cast<Base&>(d).print(); // Still callable via Base!
```

### 📁 Code Examples for Section 8
- [`24_5_Hiding_inherited_functionality/1_change_access_levels_in_derived_class.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_5_Hiding_inherited_functionality/1_change_access_levels_in_derived_class.cpp): Demonstrates promoting a protected base member to public access in a derived class via `using Base::function;`.
- [`24_5_Hiding_inherited_functionality/2_hide_functionality_in_derived_class.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_5_Hiding_inherited_functionality/2_hide_functionality_in_derived_class.cpp): Demonstrates hiding public base members by pulling them into the `private:` section of the derived class.
- [`24_5_Hiding_inherited_functionality/3_hide_functionality_in_derived_class_subvert.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_5_Hiding_inherited_functionality/3_hide_functionality_in_derived_class_subvert.cpp): Demonstrates subverting derived class hiding by casting to `Base&`.
- [`24_5_Hiding_inherited_functionality/4_using_applies_to_all_overloaded_functions_in_derived_class.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_5_Hiding_inherited_functionality/4_using_applies_to_all_overloaded_functions_in_derived_class.cpp): Shows that `using` declarations apply across all overloads sharing the same identifier.
- [`24_5_Hiding_inherited_functionality/5_delete_function_in_derived_class.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_5_Hiding_inherited_functionality/5_delete_function_in_derived_class.cpp): Demonstrates marking inherited base functions as `= delete` in the derived class.

---

## 9 — Multiple Inheritance

**Multiple inheritance** allows a derived class to inherit members from more than one base class:

```cpp
class Teacher { /* ... */ };
class Researcher { /* ... */ };

// Professor inherits from both Teacher AND Researcher:
class Professor : public Teacher, public Researcher
{
    // ...
};
```

### Mixins and CRTP

A **mixin** is a small, specialized class designed to be mixed into other classes via inheritance to add specific behaviors without being instantiated on its own. Mixins typically do not use virtual functions.

Mixins frequently employ the **Curiously Recurring Template Pattern (CRTP)**, where a derived class inherits from a templated base class instantiated with the derived class itself:

```cpp
template <typename Derived>
class Cloneable
{
public:
    Derived clone() const
    {
        // Upcasts 'this' to the concrete Derived type at compile time:
        return static_cast<const Derived&>(*this);
    }
};

class MyClass : public Cloneable<MyClass>
{
    // ...
};
```

### Problems with Multiple Inheritance

1. **Ambiguity**: If multiple base classes declare a function with the same name, calling that function on the derived object produces a compiler ambiguity error:
   ```cpp
   class USBDevice { public: long getID(); };
   class WirelessDevice { public: long getID(); };
   class WirelessDongle : public USBDevice, public WirelessDevice {};

   WirelessDongle d;
   // d.getID(); // Compile ERROR: Ambiguous! USBDevice::getID() or WirelessDevice::getID()?
   d.USBDevice::getID(); // OK: Explicitly disambiguated
   ```

2. **The Diamond Problem**: Occurs when two classes inherit from a common base class, and a derived class inherits from both of them:

```
        ┌──────────┐
        │  Device  │
        └──────────┘
         /        \
┌───────────┐  ┌────────────────┐
│ USBDevice │  │ WirelessDevice │
└───────────┘  └────────────────┘
         \        /
       ┌────────────┐
       │ Copier/Hub │  <--- Contains TWO separate copies of Device!
       └────────────┘
```

In a standard diamond hierarchy, the bottom class receives **two separate copies** of the topmost `Device` subobject, causing memory waste and ambiguity.

> [!NOTE]
> C++ solves the diamond problem through **virtual base classes** (virtual inheritance: `class USBDevice : virtual public Device`), which guarantees that only a single, shared instance of the topmost base subobject exists in the final derived object.

### Guideline: When to Use Multiple Inheritance

> [!TIP]
> **Avoid multiple inheritance unless alternatives lead to greater complexity.** Most designs can be modeled cleanly using single inheritance combined with composition. However, multiple inheritance is safely and effectively utilized in:
> - Standard library implementations (such as `std::iostream`, which multiply inherits from `std::istream` and `std::ostream`).
> - Lightweight mixin utility classes.

### Multiple Inheritance, Mixins, and `constexpr`

- Non-virtual multiple inheritance works in `constexpr`. Bases are constructed in declaration order, and converting a `Derived*` to its second base adjusts the pointer; the round trip with `static_cast` can be checked by `static_assert`.
- Ambiguous names are still compile errors; qualify them (`d.Left::id()`).
- CRTP mixins use `static_cast<const Derived&>(*this)`, which is a constant expression, so mixin code can be `constexpr`.
- **Empty base optimization (EBO):** an empty base (such as a stateless mixin) takes no space, so `static_assert(sizeof(Price) == sizeof(int))` holds. C++20 `[[no_unique_address]]` does the same for an empty **member**.
- Virtual inheritance blocks `constexpr` constructors up to C++23 (C++26 P3533 lifts it): [Chapter 25](../25_Virtual_Functions/Readme.md).

### 📁 Code Examples for Section 9
- [`24_6_Multiple_inheritance/1_multiple_inheritance.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_6_Multiple_inheritance/1_multiple_inheritance.cpp): Demonstrates basic syntax for multiple inheritance and constructor invocation order.
- [`24_6_Multiple_inheritance/2_multiple_inheritance_ambiguity.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_6_Multiple_inheritance/2_multiple_inheritance_ambiguity.cpp): Demonstrates resolving member function naming collisions between multiple base classes using explicit scope resolution.
- [`24_6_Multiple_inheritance/3_constexpr_multiple_inheritance_and_mixins.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/24_Inheritance/24_6_Multiple_inheritance/3_constexpr_multiple_inheritance_and_mixins.cpp): `constexpr` multiple inheritance with pointer adjustment, ambiguity, CRTP mixins, empty base optimization and C++20 `[[no_unique_address]]`.
