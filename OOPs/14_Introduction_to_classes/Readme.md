# 14 — Introduction to Classes

OOP brings a number of other useful concepts to the table:
- **Encapsulation**
- **Abstraction**
- **Inheritance**
- **Polymorphism**

---

## Table of Contents
1. [Introduction to Classes](#1-introduction-to-classes)
2. [Member Functions](#2-member-functions)
3. [Const Class Objects, Const Member Variables, and Const Member Functions](#3-const-class-objects-const-member-variables-and-const-member-functions)
4. [Public and Private Members, Access Specifiers, and Access Functions](#4-public-and-private-members-access-specifiers-and-access-functions)
5. [Member Functions Returning References to Data Members](#5-member-functions-returning-references-to-data-members)
6. [Encapsulation (The Benefits of Data Hiding)](#6-encapsulation-the-benefits-of-data-hiding)
7. [Introduction to Constructors](#7-introduction-to-constructors)
8. [Constructor Member Initializer Lists](#8-constructor-member-initializer-lists)
9. [Default Constructors and Default Arguments](#9-default-constructors-and-default-arguments)
10. [Delegating Constructors](#10-delegating-constructors)
11. [Temporary Class Objects](#11-temporary-class-objects)
12. [Introduction to the Copy Constructor](#12-introduction-to-the-copy-constructor)
13. [Class Initialization and Copy Elision](#13-class-initialization-and-copy-elision)
14. [Converting Constructors and the `explicit` Keyword](#14-converting-constructors-and-the-explicit-keyword)
15. [Constexpr Aggregates and Classes](#15-constexpr-aggregates-and-classes)

---

## 1. Introduction to Classes

- **Structs are aggregates.** As useful as structs are, structs have a number of deficiencies.

### What is an Aggregate?

An **aggregate** is a class/struct that is simple enough that C++ allows its members to be initialized directly using `{}` without requiring a user-defined constructor.

> [!IMPORTANT]
> The key idea: **an aggregate exposes its data members for direct initialization** (aggregate initialization).

```cpp
struct Point { int x; int y; };
Point p{10, 20};   // p.x == 10, p.y == 20  -- aggregate initialization
```

### Why Does C++ Have Aggregates?
- C++ retained C-style struct direct initialization so that **simple data-holder types** can be initialized naturally with braces without writing a constructor.
- Aggregates are particularly useful for **data-oriented types** whose main purpose is to hold data.

### Important Correction: `struct` Does NOT Mean Aggregate

> [!CAUTION]
> Do **not** assume `struct` = aggregate. Both `struct` and `class` are class types in C++. A type is an aggregate only if it satisfies the language's aggregate requirements.

- The **only** language-level differences between `struct` and `class` are **two defaults**:

| Keyword | Default member access | Default base-class access |
|---|---|---|
| `struct` | `public` | `struct D : B` → **public** inheritance |
| `class` | `private` | `class D : B` → **private** inheritance |

- You can have an **aggregate declared with `class`** if it satisfies the requirements:

```cpp
class Point { 
public: 
    int x; 
    int y; 
};

Point p{10, 20};   // still aggregate initialization (all members public, no ctors)
```

- Conversely, a **`struct` with `private` (or `protected`) data members is NOT an aggregate**:

```cpp
struct SecretPoint {
    int x;       // public by default
private:
    int y;       // private member -> immediately disqualifies SecretPoint from being an aggregate!
};

// Attempting aggregate initialization:
// SecretPoint sp{10, 20}; // COMPILE ERROR: cannot aggregate-initialize SecretPoint (has private member 'y')
```

> [!IMPORTANT]
> According to C++ standard `[dcl.init.aggr]`, an aggregate cannot have any `private` or `protected` non-static data members. Therefore, adding even a single `private:` member to a `struct` immediately destroys its aggregate status, making `{}` aggregate initialization impossible unless a matching constructor is provided.

### Full Aggregate Requirements (C++20)

An aggregate is an array, or a class with:

| Requirement | Notes |
|---|---|
| No user-declared or inherited constructors | **C++20** counts `= default` and `= delete` too. C++11–17 only rejected user-*provided* or `explicit` constructors, so `S() = default;` was still an aggregate |
| No `private`/`protected` **non-static** data members | private **static** members and member functions are fine |
| No virtual functions | |
| No virtual, `private` or `protected` base classes | public bases allowed since **C++17** |

Allowed in an aggregate: member functions (including `const` ones), static members, a destructor, assignment operators, `const` and reference members, default member initializers (C++14), public bases (C++17).

```cpp
struct DefaultedCtor { int x; DefaultedCtor() = default; };
static_assert(!std::is_aggregate_v<DefaultedCtor>);   // C++20; it WAS an aggregate in C++17
struct ConstAndRef { const int c; int& r; };
static_assert(std::is_aggregate_v<ConstAndRef>);      // const/reference members keep aggregate status
```



### Aggregate Initialization vs. Constructor (List) Initialization

The syntax can look **identical**, but the mechanism is completely different:

```cpp
// Aggregate: members initialized directly
struct Point { int x; int y; };
Point p{10, 20};   // aggregate initialization -- no constructor called

// Constructor: brace-init calls the constructor
struct Point2 { int x; int y; Point2(int x, int y) : x(x), y(y) {} };
Point2 p2{10, 20}; // NOT aggregate init -- calls Point2(int, int)
```

> [!WARNING]
> Once a **user-declared constructor** is added, `{}` brace-init calls the constructor — it is **no longer aggregate initialization**, even if the syntax looks the same.

### Partial Brace Initialization (Important Behavior)

If **fewer initializers** are provided than there are members, the remaining members are **value-initialized** (zero for scalars, default-constructed for class types):

```cpp
struct Point { int x; int y; };
Point p{5};     // p.x == 5, p.y == 0   (y is value-initialized to 0)
Point q{};      // q.x == 0, q.y == 0   (both value-initialized)
```

> [!NOTE]
> This is **different** from leaving members uninitialized, which produces **indeterminate values** (UB if read).

### C++14: Default Member Initializers Are Allowed in Aggregates

- Before C++14, a class with brace-or-equal default member initializers was **NOT** an aggregate.
- Since **C++14**, default member initializers are permitted in aggregates:

```cpp
struct Config { int width = 800; int height = 600; };  // C++14+ aggregate
Config c{};            // width=800, height=600  (uses defaults)
Config c2{1920};       // width=1920, height=600 (second member uses its default)
Config c3{1920, 1080}; // width=1920, height=1080
```

- If an explicit initializer is provided for a member, it **overrides** the default member initializer.

### C++20: Designated Initializers Work with Aggregates

**Designated initializers** allow members to be initialized **by name**, and they only work on aggregates:

```cpp
struct Point { int x; int y; };
Point p{.x = 10, .y = 20};  // C++20 designated initializer -- clearer than {10, 20}
Point q{.y = 5};             // x is value-initialized to 0
```

> [!IMPORTANT]
> Designated initializers **only work on aggregates**. Types with user-declared constructors cannot use them.
> Order must match declaration order in C++20 (unlike C99 which allowed out-of-order).

### Declaration Keywords on Data Members

Which keywords a data member can carry (full rules: [cheat sheet](../../Declaration_Keywords_Cheat_Sheet.md), Sections 5.3–5.4):

| Keyword on a non-static data member | Effect | Covered in |
|---|---|---|
| `const`, reference (`T&`) | per-object constant; deletes copy/move assignment | [Section 3](#const-member-variables-const-non-static-data-members) |
| `mutable` | modifiable even in `const` objects | [Section 3](#mutable-data-members) |
| `volatile` | every access is a real memory access; the class is no longer a literal type | [Section 3](#volatile-and-const-volatile-member-functions) |
| `alignas(N)` | alignment of the member (and so of the class) | |
| `[[no_unique_address]]` (C++20) | an empty member may take no space | [Chapter 24](../24_Inheritance/Readme.md) |
| `[[deprecated]]`, `[[maybe_unused]]` | diagnostics (g++ 11 ignores `[[maybe_unused]]` on members) | |
| bit-field `: N` | uses N bits; default member initializer allowed since C++20 | |
| `static` | makes it a **static** data member, which may then be `inline`, `constexpr`, `constinit`, `thread_local`, or use `auto` | [Chapter 15](../15_More_on_Classes/Readme.md) |

> [!IMPORTANT]
> **Not allowed** on a non-static data member: `constexpr`, `constinit`, `inline`, `extern`, `thread_local`, `register`, `auto` (as the type).


### The Class Invariant Problem
For class types which include structs, classes, and unions:
- Perhaps the biggest difficulty with structs is that **they do not provide an effective way to document and enforce class invariants.**
- A **class invariant** is a condition that **must be true throughout the lifetime of an object** in order for the object to remain in a valid state. An object that has a violated class invariant is said to be in an **invalid state**, and unexpected or **undefined behavior** may result from further use of that object.

### 📁 Code Examples for Section 1
- [`classes_need.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_1_Introduction_to_classes/classes_need.cpp) — Demonstrates the class invariant problem: struct with a zero-denominator fraction causing divide-by-zero
- [`1_struct_with_private_not_aggregate.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_1_Introduction_to_classes/1_struct_with_private_not_aggregate.cpp) — Demonstrates `struct` with private members is NOT an aggregate; verified via `std::is_aggregate_v` and compiler rejection of brace init
- [`2_partial_brace_init.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_1_Introduction_to_classes/2_partial_brace_init.cpp) — Partial brace initialization: remaining members value-initialized (zeroed), not left indeterminate
- [`3_cpp14_default_member_init.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_1_Introduction_to_classes/3_cpp14_default_member_init.cpp) — C++14: default member initializers are allowed in aggregates; defaults vs. explicit override
- [`4_cpp20_designated_initializers.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_1_Introduction_to_classes/4_cpp20_designated_initializers.cpp) — C++20 designated initializers (`.x = 10`) on aggregates; only works on aggregates, order rules
- [`5_aggregate_rules_and_data_member_keywords.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_1_Introduction_to_classes/5_aggregate_rules_and_data_member_keywords.cpp) — Full C++20 aggregate rules checked with `std::is_aggregate_v`, struct vs class default base access, and every keyword a data member can (and cannot) carry

---

## 2. Member Functions

- Functions that belong to a class type are called **member functions**.
- Functions that are not member functions are called **non-member functions** (or occasionally **free functions**).
- As a reminder, a definition is also a declaration, so if we define a member function inside the class, that counts as a declaration.
- Member functions defined inside the class type definition are **implicitly inline**, so they will not cause violations of the **one-definition rule** if the class type definition is included into multiple code files.
- **All (non-static) member functions must be called using an object of that class type.**
- The object that a member function is called on is **implicitly passed** to the member function. For this reason, the object that a member function is called on is often called the **implicit object**.
- With non-member functions, we have to explicitly pass an object to the function to work with, and members are explicitly accessed through that object.
- **Member variables and functions can be defined in any order.**

### Why "Any Order" Works: The Complete-Class Context

Normally in C++, a name must be **declared before it is used**. Inside a class there is an important exception: the **body of a member function is analyzed as if the entire class were already complete**.

- Inside a member function body you may freely use data members and call other member functions that are declared **textually below** the function. The compiler has already seen the whole class definition before it compiles any member function body, so **forward declarations are not needed**.

```cpp
struct Widget
{
    int getDouble() { return value * 2; } // OK: 'value' is declared later, below
    int value{ 5 };                        // declared after the function that uses it
};

struct Widget2
{
    int a() { return b(); } // OK: b() is declared below a()
    int b() { return 42; }
};
```

> [!NOTE]
> The complete-class context applies to member function **bodies** and **default arguments** only.

> [!CAUTION]
> **The complete-class context does NOT apply to initialization order.**
> Being able to *name* a member declared later (allowed inside a function body) is a **completely separate thing** from the **order in which members are initialized**. A member function body runs long after the object is fully constructed, so every member already exists by then. But default member initializers and the constructor's member initializer list run **during construction**, where declaration order is strictly enforced.

> [!WARNING]
> - Data members are initialized **in order of declaration**. If the initialization of a data member accesses another data member that isn't declared until later (and thus hasn't been initialized yet), the initialization will result in **undefined behavior**.
> - For this reason, it's generally a good idea to **avoid using other members inside default member initializers**.

**Contrast the two rules:**

| Where | Order rule | Using a member declared later |
|---|---|---|
| Inside a member function **body** | Order-independent (complete-class context) | Fine — it is already fully constructed |
| Inside a **default member initializer** or **member initializer list** | Order-**dependent** | Reads it before it is initialized → **undefined behavior** |

- Member functions can be **overloaded**.
- Member functions can be used with both structs and classes.
- **However, structs should avoid defining constructor member functions**, as doing so makes them a non-aggregate.
- **A class type with a constructor is no longer an aggregate**, and we want our structs to remain aggregates.
- If your class type has no data members, **prefer using a namespace**.

### Declaration Keywords on Member Functions (Overview)

Every keyword a member function can carry, and where it is covered in depth (full rules: [cheat sheet](../../Declaration_Keywords_Cheat_Sheet.md), Sections 5.6–5.7):

| Keyword | Effect | Covered in |
|---|---|---|
| `inline` | implicit for in-class definitions (ODR) | this section |
| trailing `const`, `volatile` | type of `this`; callable on const / volatile objects | [Section 3](#const-member-functions) |
| trailing `&` / `&&` | callable on lvalues / rvalues only | [Chapter 15](../15_More_on_Classes/Readme.md#10-ref-qualifiers) |
| `static` | no `this`; called as `Class::f()` | [Chapter 15](../15_More_on_Classes/Readme.md#7-static-member-functions) |
| `constexpr` / `consteval` | may / must run at compile time | [Section 15](#15-constexpr-aggregates-and-classes), [F_Constexpr_functions](../F_Constexpr_functions/Readme.md) |
| `noexcept` | promises not to throw | [Chapter 27](../27_Exceptions/Readme.md) |
| `virtual`, `override`, `final`, `= 0` | dynamic dispatch | [Chapter 25](../25_Virtual_Functions/Readme.md) |
| `explicit` | conversion operators only | [Chapter 21](../21_Operator_Overloading/Readme.md) |
| `= default` / `= delete` | generated / forbidden | [Sections 9](#9-default-constructors-and-default-arguments) and [12](#12-introduction-to-the-copy-constructor) |
| `friend` | grants access to a non-member or another class's member | [Chapter 15](../15_More_on_Classes/Readme.md#8-friend-non-member-functions) |
| `[[nodiscard]]`, `[[deprecated]]` | warning for an ignored result / any use | |
| explicit object parameter (C++23) | `int f(this const S& self)`: deducing this | [Chapter 15](../15_More_on_Classes/Readme.md) |
| `static operator()` / `operator[]` (C++23) | operators without an object | |

> [!IMPORTANT]
> **Not allowed** on member functions: `mutable`, `thread_local`, `extern`, `constinit`, `register`.

### Member Functions Defined Outside the Class: Which Keywords Are Repeated?

| Where | Keywords | Error if wrong |
|---|---|---|
| In-class declaration **only** | `static`, `virtual`, `override`, `final`, `explicit`, `friend`, default arguments, `= 0` | e.g. *"'virtual' outside class declaration"*, *"virt-specifiers ... not allowed outside a class definition"* |
| **Both** declaration and definition | `const`, `volatile`, `&` / `&&` | *"no declaration matches"* |
| **Both** | `noexcept` | *"different exception specifier"* |
| **Both** | `constexpr` / `consteval` | *"redeclaration differs in 'constexpr'"* |
| Either | `inline` (write it on the definition when it sits in a header), attributes such as `[[nodiscard]]` (put them on the in-class declaration) | |

```cpp
class Account
{
public:
    explicit Account(int balance);
    static int count();
    virtual int fee() const;
    int balance() const noexcept;
};
Account::Account(int balance) : m_balance{ balance } {}   // no explicit
int Account::count() { return s_count; }                  // no static
int Account::fee() const { return 1; }                    // no virtual, const repeated
int Account::balance() const noexcept { return m_balance; }
```

- `= default` may be written on an out-of-class definition. `= delete` must be on the **first** declaration (g++ 11 silently accepts a later `= delete`; GCC 14 warns).
- A pure virtual function may still be defined outside the class (without `= 0`).

### What Member Functions Can and Cannot Be Overloaded On

| Can overload on | Cannot overload on |
|---|---|
| parameter list | return type alone |
| trailing `const` / `volatile` | `static` vs non-static with the same parameters |
| ref-qualifier (`&`, `&&`, `const &`); if one overload with the same parameters has one, all must | `noexcept` alone |

- A temporary (rvalue) can call a non-const member function that has no ref-qualifier.

> [!NOTE]
> **C++20 modules:** inside a named module, a member function defined in the class is **not** implicitly `inline` (P1779). The implicit-inline rule applies to ordinary headers and the global module.


### 📁 Code Examples
- [`1_member_function_example.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_2_Member%20functions/1_member_function_example.cpp) — Basic member function usage
- [`2_member_funtions_overload.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_2_Member%20functions/2_member_funtions_overload.cpp) — Member function overloading
- [`3_member_order_and_init_order.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_2_Member%20functions/3_member_order_and_init_order.cpp) — Complete-class context (member function bodies are order-independent) vs. initialization order (declaration-order dependent; using a later member in an initializer is UB)
- [`4_member_vs_nonmember.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_2_Member%20functions/4_member_vs_nonmember.cpp) — Same operation as a member function (implicit object) vs. a non-member function (object passed explicitly); also shows member functions on a `class`, not only a `struct`
- [`5_struct_ctor_breaks_aggregate_and_namespace.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_2_Member%20functions/5_struct_ctor_breaks_aggregate_and_namespace.cpp) — A user-declared constructor removes a struct's aggregate status (verified via `std::is_aggregate_v`); and when a type would have no data members, prefer a namespace
- [`6_odr_implicit_inline/`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_2_Member%20functions/6_odr_implicit_inline) — **Multi-file example:** two translation units both include a class whose member functions are defined in-class; they link with no "multiple definition" error because in-class member functions are implicitly `inline` (ODR-exempt). See the folder's `README.md` for the build command and the non-inline contrast that *does* fail to link.
- [`7_member_function_keywords_overview.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_2_Member%20functions/7_member_function_keywords_overview.cpp) — One class using every keyword a member function can carry (`const`, `volatile`, `&`/`&&`, `static`, `constexpr`, `consteval`, `noexcept`, `virtual`/`override`/`final`/`= 0`, `explicit` conversion, `= default`/`= delete`, hidden `friend`, `[[nodiscard]]`, `[[deprecated]]`, C++23 deducing this and `static operator()`), plus the invalid ones
- [`8_out_of_class_definition_keyword_rules.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_2_Member%20functions/8_out_of_class_definition_keyword_rules.cpp) — Which keywords stay on the in-class declaration, which must be repeated on an out-of-class definition, and the error for each mistake
- [`9_member_function_overloading_rules.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_2_Member%20functions/9_member_function_overloading_rules.cpp) — Overloading on `const` and ref-qualifiers; return type alone, static vs non-static, mixed ref-qualifiers and `noexcept` alone are errors

---

## 3. Const Class Objects, Const Member Variables, and Const Member Functions

- **Const objects must be initialized at the time of creation.**
- Modifying the data members of const objects is **disallowed**:
  - Changing member variables directly (if they are public).
  - Calling member functions that set the value of member variables.
- **Const objects may not call non-const member functions.**
- **A const object can only call const member functions (and static functions).**

### Const Objects and Default Initialization
"Must be initialized" has a precise meaning for class types. A const object written with no initializer at all (`const T obj;`) uses **default-initialization**, and it compiles only if `T` is **const-default-constructible**:
1. `T` has a **user-provided** default constructor, **or**
2. every data member of `T` has a **default member initializer**.

**Why:** otherwise the members would hold indeterminate values, and because the object is const, those garbage values could never be fixed.

> [!NOTE]
> A defaulted constructor (`T() = default;` on its first declaration) is **not** user-provided, so it does not satisfy rule 1.

> [!TIP]
> Adding `{}` (**value-initialization**) always works, because it zero-initializes the members.

```cpp
struct NoInitializers { int x; int y; };
struct WithInitializers { int x{}; int y{ 5 }; };

const WithInitializers a;    // OK: every member has a default member initializer
// const NoInitializers b;   // ERROR: uninitialized 'const b'
const NoInitializers c{};    // OK: value-initialization zeroes x and y
```

### When Does an Object Become Const? (Construction and Destruction)
- `const` does **not** apply while the constructor runs. The constructor of a const object can (and must) write to the members. Constness begins only when the constructor of the most derived object **finishes**.
- `const` stops applying when the destructor **starts**. The destructor of a const object can modify members (release resources, reset handles).
- That is why constructors and destructors are always called with a non-const `this`, and why neither can be declared `const`.

```cpp
class Counter
{
    int m_value{};
public:
    Counter(int start) { m_value = start; m_value *= 2; } // OK for a const Counter: not const yet
    ~Counter() { m_value = 0; }                            // OK for a const Counter: no longer const
};

const Counter c{ 21 };   // const only between the end of the ctor and the start of the dtor
```

### Const Member Variables (Const Non-static Data Members)
A **const member variable** is a **per-object constant**: each object can hold a different value, fixed once at construction and never changed for the lifetime of that object.

```cpp
class Account
{
    const int m_id;                         // must be set by every constructor
    const std::string m_currency{ "USD" };  // default member initializer
    double m_balance{};                     // ordinary, changeable member
public:
    Account(int id) : m_id{ id } {}
    Account(int id, std::string_view cur) : m_id{ id }, m_currency{ cur } {}
};
```

| | **Const object** | **Const member variable** |
|---|---|---|
| What is const | Every member, for that **one object** | That **one member**, in **every object** of the class |
| Declared as | `const Account a{ 1 };` | `const int m_id;` inside the class |

> [!NOTE]
> For a value that is the same for **every** object, use a `static const` / `static constexpr` member instead. Static members are covered in Chapter 15.

#### How Const Member Variables Must Be Initialized
A const member must be **initialized**, by one of:
- a **default member initializer**: `const std::string m_currency{ "USD" };`
- the **member initializer list**: `Account(int id) : m_id{ id } {}`

If both exist, the member initializer list wins over the default member initializer.

```cpp
Account(int id) { m_id = id; }   // ERROR: assignment of read-only member
```

- **Why:** by the time the constructor body runs, every member is already initialized ([Section 8](#8-constructor-member-initializer-lists)), so `=` in the body is **assignment**, not initialization, and a const member cannot be assigned.
- A `const int` left out of the member initializer list (with no default member initializer) is also an error: *"uninitialized const member"*.

> [!IMPORTANT]
> This is one of the cases where the member initializer list is **mandatory**, not just preferred. The others are reference members, and members or bases with no default constructor.

#### A Const Member Variable Is Const Even in a Non-const Object
- Non-const member functions cannot modify it either:

```cpp
void deposit(double amount)
{
    m_balance += amount;   // OK: ordinary member
    // m_id = 0;           // ERROR: still const inside a non-const member function
}
```

- A const member cannot be `mutable` (`mutable const` contradicts itself, see [Mutable Data Members](#mutable-data-members)).

> [!WARNING]
> Casting const away and writing to a const member is **undefined behavior, even in a non-const object**: `const_cast<int&>(obj.m_id) = 99;`. Contrast with `const_cast` on `this`, where the object may have been created non-const. A const member is **always** created const.

#### Only Static Members May Be `constexpr`

```cpp
constexpr int limit{ 10 };          // ERROR: non-static data member cannot be constexpr
static constexpr int limit{ 10 };   // OK: class-wide compile-time constant
```

- **Why:** a non-static member lives inside each object, which may be created at runtime, so its value cannot be a compile-time constant of the class.

#### Const Member Variables and the Implicit Default Constructor
If a const member has **no default member initializer** (and is not of a class type with a user-provided default constructor), the implicit default constructor is **deleted**, because it would leave the const member uninitialized forever. `= default` is deleted for the same reason.

```cpp
class NoInit { const int m_value; public: int get() const { return m_value; } };
// NoInit n;     // ERROR: use of deleted function 'NoInit::NoInit()'
```

> [!TIP]
> Fix: give the const member a default member initializer, or write a constructor that initializes it.

**Aggregates** may have const members. Aggregate initialization works, and `{}` value-initializes the const member to 0. Plain default-initialization does not:

```cpp
struct Point { const int x; const int y; };
Point p{ 1, 2 };     // OK
Point origin{};      // OK: x and y are 0
// Point q;          // ERROR: use of deleted function 'Point::Point()'
// p.x = 5;          // ERROR: assignment of read-only member
```

#### The Hidden Costs: Assignment Is Deleted and Moves Become Copies
- Copy **construction** still works: it initializes the const member of a **new** object, which is allowed.
- Copy **assignment** and move **assignment** are implicitly **deleted**: the const member cannot be assigned.

```cpp
b = a;                       // ERROR: copy assignment is deleted
b = Employee{ "Bob", 50 };   // ERROR: move assignment is deleted
std::swap(a, b);             // ERROR: swap needs move assignment
staff.erase(staff.begin());  // ERROR: vector::erase shifts elements by assignment
std::sort(/* ... */);        // ERROR: sort moves elements by assignment
staff.push_back(e);          // OK: constructs, does not assign
```

> [!NOTE]
> Chapter 21 shows how to write `operator=` by hand to assign only the non-const members.

> [!CAUTION]
> Move **construction** silently **copies** a const member. `std::move` on a const member produces `const T&&`, which cannot bind to `T&&` (the move constructor's parameter), so the copy constructor is chosen. For a `const std::string` member that is a full string copy where a cheap move was expected. After `Employee moved{ std::move(source) };`, `source.name` still holds the whole string. (Move semantics are covered in Chapter 22.)

#### Best Practice: Prefer Private Non-const Members with Getters
- **C++ Core Guidelines C.12:** *"Don't make data members const or references in a copyable or movable type."*
- To make a value unchangeable for callers, make the member **private and non-const** and provide only a **getter** (no setter). Callers still cannot change it, but the class stays assignable, swappable, sortable, and cheaply movable.

```cpp
class Employee
{
    std::string m_name{};      // private, non-const: immutable to callers
public:
    const std::string& name() const { return m_name; }   // getter only, no setName()
};
```

- For a value that is the same for every object, use **`static constexpr`** (class-wide constant).

> [!TIP]
> Const members are reasonable when the type is non-copyable and non-movable anyway, or is never reassigned (e.g. an immutable configuration object always handled through a pointer or reference).

#### Const Pointer Member vs Pointer-to-const Member
Two different "const"s, with very different effects on the class:

| Declaration | What is const | Re-point `p`? | Write `*p`? | Class assignable? |
|---|---|---|---|---|
| `int* const p` | The **member** | No | Yes | **No** (like any const member) |
| `const int* p` | The **pointee** | Yes | No | **Yes** |

```cpp
struct ConstPtrMember   { int* const p; };
struct PtrToConstMember { const int* p; };

ConstPtrMember c1{ &x };    *c1.p = 10;  /* c1.p = &y;  ERROR */
PtrToConstMember c2{ &x };  c2.p = &y;   /* *c2.p = 20; ERROR */
```

> [!NOTE]
> **Reference members** behave like const members: they must be initialized in the member initializer list, can never be reseated, and also make copy/move assignment deleted. Like pointers, they do **not** make the referent const (see [shallow constness](#shallow-constness-pointer-and-reference-members)).

### Const Member Functions
- A **const member function** is a member function that **guarantees it will not modify the object** or call any non-const member functions (as they may modify the object).
- For member functions defined outside of the class definition, the `const` keyword **must be used on both** the function declaration in the class definition, and on the function definition outside the class definition.
- **Constructors may not be made const**, as they need to initialize the members of the object, which requires modifying them.
- Const member functions **can**:
  - Modify non-members (such as local variables and function parameters).
  - Call non-member functions per usual.
  - Call const member functions.
  - The `const` **only applies to members**.
- Const member functions **may be called on non-const objects**.
- Const objects via pass by const reference.
- Member function const and non-const overloading.

### `const` Is Part of the Signature: Overriding and Ref-Qualifiers

For virtual functions the trailing `const` must match exactly:

```cpp
struct Shape  { virtual int area() const { return 0; } };
struct Buggy  : Shape { int area() { return 9; } };            // does NOT override: hides Shape::area
struct Checked : Shape { int area() override { return 9; } };  // ERROR: marked 'override', but does not override
const Shape& s{ Buggy{} };   // s.area() == 0: Shape's version runs (silent bug)
```

- GCC 14 warns about `Buggy` with `-Wall` (*"was hidden"*, `-Woverloaded-virtual`). Always write `override` ([Chapter 25](../25_Virtual_Functions/Readme.md)).

`const` combined with ref-qualifiers ([Chapter 15](../15_More_on_Classes/Readme.md#10-ref-qualifiers)):

| Form | Callable on |
|---|---|
| `f() const` | any object: const or non-const, lvalue or rvalue |
| `f() const &` | also any object (a `const &` binds rvalues), unless an `&&` overload exists |
| `f() &` | non-const lvalues only |
| `f() &&` | rvalues only (temporaries, `std::move(x)`) |
| `f() const &&` | const rvalues (rare; e.g. `= delete` it to forbid calls on const temporaries) |

- Typical pair: `const T& get() const &` and `T get() &&` (move the member out of a temporary).
- `const` and `noexcept` are independent (`int size() const noexcept` is common). `const` and `static` never combine. `const` and `constexpr` are independent since C++14 ([below](#constexpr-member-functions-are-not-implicitly-const-since-c14)).

### Static Member Functions Cannot Be Const
- The trailing `const` of a member function qualifies the **implicit object** (`*this`).
- A static member function has **no `this` pointer**, so there is nothing to make const.
- For the same reason, static member functions cannot be `volatile` or ref-qualified (`&` / `&&`).
- A const object may still call a static member function: the function cannot touch any object's non-static members, so the call is always safe.

```cpp
class Config
{
    static inline int s_instances{ 0 };
public:
    static int instances() { return s_instances; }          // no 'this', so no const
    // static int instances() const { return s_instances; } // ERROR: cannot have cv-qualifier
};
```

### Overload Resolution: Calling the Const Overload from a Non-const Object
- A non-const object **always** picks the non-const overload (it is an exact match, no `const` has to be added).
- A const object can only pick the const overload.
- To call the const overload on a non-const object, view the object through a const reference:

```cpp
Document doc{};
doc.view();                                 // non-const overload
std::as_const(doc).view();                  // const overload. C++17, <utility>. Preferred: intent is obvious
static_cast<const Document&>(doc).view();   // const overload, any standard
```

> [!NOTE]
> `std::as_const` is deleted for rvalues (`as_const(const T&&) = delete`), so it cannot hand out a dangling reference to a temporary.

### Avoiding Duplicated Logic in Const and Non-const Overloads
A const/non-const overload pair often contains the same logic (bounds checks, logging, lookups). Writing it twice means fixing every bug twice.

**Idiom** (Scott Meyers, *Effective C++* Item 3): write the logic **once** in the const version, and make the non-const version call it and cast the const away from the result:

```cpp
const int& at(std::size_t i) const
{
    if (i >= m_data.size()) throw std::out_of_range{ "at" };  // the ONE copy of the logic
    return m_data[i];
}
int& at(std::size_t i)
{
    return const_cast<int&>(std::as_const(*this).at(i));      // reuse the const version
}
```

- **Why this is safe:** the non-const version can only be called on a non-const object, so the object we cast const away from was never really const.

> [!WARNING]
> Never do the reverse (the const version calling the non-const one). That would let a const object run code that is allowed to modify it.

**C++23 alternative:** **deducing `this`** (explicit object parameter) replaces the pair with **one** function. `self` is deduced as `T&` or `const T&`, so the return type follows automatically:

```cpp
auto& at(this auto& self, std::size_t i) { /* checks */ return self.m_data[i]; }
```

> [!NOTE]
> Deducing `this` requires GCC 14+, Clang 18+, or MSVC 19.32+. Explicit object parameters are introduced in Chapter 15.

### Casting Const Away from `this`: Legal vs Undefined Behavior
- Inside a const member function, `this` has type `const T*`.
- `const_cast<T*>(this)` **always compiles**. Whether **modifying** the object through it is legal depends on how the object was created, not on the function:

| How the object was created | Modifying through `const_cast<T*>(this)` |
|---|---|
| **Non-const**, called through a const function or const reference | Legal |
| **Const** | **Undefined behavior** |

- **Why UB:** the compiler may place a const object in read-only memory, or assume its value never changes and optimize based on that.

```cpp
int read() const { ++const_cast<Sensor*>(this)->m_reads; return 42; } // BAD PRACTICE

Sensor s{};          const Sensor& view{ s };  view.read();  // legal: s was never const
const Sensor cs{};   // cs.read();                           // UB: cs was created const
```

> [!WARNING]
> A const member function cannot tell which case it is in, so modifying through `const_cast<T*>(this)` is a bug waiting to happen. Use `mutable` for hidden state instead. The only routine safe use is the duplication idiom above, where the object is known to be non-const.

### Shallow Constness: Pointer and Reference Members
`const` is **shallow**. It protects the members themselves, not what they point or refer to. Inside a const member function:

| Member | Becomes | Can the const function modify the data? |
|---|---|---|
| `int* m_ptr` | `int* const` | **Yes**: the pointer is locked, the pointee is still writable |
| `int& m_ref` | (unchanged) | **Yes**: the referent is still writable (a reference can never be reseated anyway) |
| `std::unique_ptr<int> m_up` | `const std::unique_ptr<int>` | **Yes**: `operator*` still returns `int&` |
| `std::vector<int> m_vec` | `const std::vector<int>` | **No**: vector is deep-const, its const `operator[]` returns `const int&` |

So a const member function can silently change data the object "owns" through a pointer:

```cpp
void sneaky() const
{
    *m_ptr = 100;        // compiles: the pointee is not const
    // m_ptr = nullptr;  // ERROR: the pointer itself is const
}
```

**Fixes:**
1. Expose the pointed-to data only through a const/non-const accessor pair returning `const T&` / `T&`.
2. **`std::experimental::propagate_const<std::unique_ptr<T>>`** (Library Fundamentals TS v2) makes the pointee const inside const member functions.

```cpp
#include <experimental/propagate_const>
std::experimental::propagate_const<std::unique_ptr<int>> m_up{ std::make_unique<int>(3) };
void tryModify() const { /* *m_up = 300; */ }   // ERROR if uncommented: pointee is const here
```

> [!NOTE]
> `propagate_const` ships with libstdc++ and libc++ in `<experimental/propagate_const>`, but is not part of the C++ standard yet.

> [!IMPORTANT]
> Interview angle: *"Can a const member function modify data?"* Yes: `mutable` members, and anything reached through pointer or reference members.

### Returning by Const Value Is an Anti-pattern

```cpp
const std::string getName() const;   // BAD: the returned temporary is const
std::string getName() const;         // GOOD
```

- A const temporary cannot bind to `T&&` (the parameter of the move constructor and move assignment), so the caller's `x = obj.getName();` falls back to a **copy**.
- The trailing `const` (on the function) is fine. Only `const` on the **return type** hurts.

> [!NOTE]
> **Historical note:** pre-C++11 advice was to return const values from operators such as `operator+` so that `(a + b) = c;` would not compile. In C++11 and later, ref-qualify the assignment operator instead: `T& operator=(const T&) &;` (assignment only allowed on lvalues). Ref-qualifiers are covered in Chapter 15. Move semantics are covered in Chapter 22.

### `constexpr` Member Functions Are Not Implicitly Const (Since C++14)
- **C++11:** a `constexpr` non-static member function was implicitly `const`.
- **C++14:** that rule was removed, so `constexpr` functions can modify members during compile-time evaluation. `constexpr` and `const` are now **independent**.

```cpp
constexpr int getX() const { return m_x; }   // callable on const (and constexpr) objects
constexpr int getXNoConst() { return m_x; }  // C++14+: NOT const
```

> [!CAUTION]
> Code that relied on the C++11 rule stops compiling on const objects in C++14 and later, unless `const` is written explicitly.

- `constexpr` objects are implicitly const, so they can only call the const ones. (Constexpr classes are covered in [Section 15](#15-constexpr-aggregates-and-classes) of this chapter.)

### `volatile` and `const volatile` Member Functions
The trailing qualifier of a member function sets the type of `this`:

| Declaration | Type of `this` |
|---|---|
| `void f();` | `T*` |
| `void f() const;` | `const T*` |
| `void f() volatile;` | `volatile T*` |
| `void f() const volatile;` | `const volatile T*` |

- All four can be overloaded. A `volatile` object can only call `volatile` (or `const volatile`) member functions, exactly as a const object can only call const ones.
- Use case: classes modeling memory-mapped hardware registers. Rare in application code.

> [!WARNING]
> `volatile` is **not** a thread-synchronization tool. Use `std::atomic` or a mutex for threads.

### Mutable Data Members
In C++, the **`mutable` keyword** can be applied to a non-static, non-const class member variable:
- A `mutable` data member **can be modified even when the object is const**, and can be modified inside `const` member functions.

**In simple words:** `const` normally locks every data member of the object. `mutable` exempts **one** member from that lock. Everything else stays locked.

```cpp
struct Date
{
    int year{};
    int month{};
    mutable int day{};                     // exempt from the const lock

    void incrementDay() const { day++; }   // OK: day is mutable
};

const Date today{2025, 11, 18};
today.day += 1;         // OK: direct modification of a mutable member on a const object
today.incrementDay();   // OK: a const member function may modify a mutable member
// today.year = 2026;   // ERROR: year is not mutable
// today.month += 1;    // ERROR: month is not mutable
```

**Where to use it:** for hidden bookkeeping that is not part of what the object represents. Typical uses:
- a counter of how many times a getter was called
- a cache holding a result that was already calculated
- a `std::mutex` that must be locked inside `const` member functions

Changing this data does not change what the object means to the caller, so the object still "looks unchanged" from outside even though it was `const`.

**Two meanings of "const":**

| Term | Meaning | Who checks it |
|---|---|---|
| **Bitwise constness** | Not a single bit of the object's memory changes | The compiler |
| **Logical constness** | The object looks and behaves the same to the caller | The programmer |

`mutable` lets a class stay *logically* const even when some hidden bits (a counter, a cache) change.

> [!WARNING]
> The `Date` example above compiles, but it is a poor use of `mutable`. The day is part of what a `Date` means, so changing it on a `const Date` breaks the promise that `const` makes. Use `mutable` only for hidden bookkeeping (counters, caches, mutexes), never for the real data of the object.

A realistic example, where the visible data (`m_data`) stays locked and only the hidden counter changes:

```cpp
class DataViewer
{
    std::string m_data{};
    mutable int m_viewCount{ 0 }; // mutable member

public:
    DataViewer(std::string_view data) : m_data{ data } {}

    const std::string& getData() const
    {
        ++m_viewCount; // Allowed in const member function!
        return m_data;
    }

    int getViewCount() const { return m_viewCount; }
};
```

**Where `mutable` is NOT allowed:**

| Member kind | Why `mutable` is rejected |
|---|---|
| `static` members | A static member does not belong to any object, so object constness never applies |
| `const` members | "mutable const" contradicts itself |
| Reference members | A reference can never be reseated, so there is nothing to exempt (the referent is already modifiable, see [shallow constness](#shallow-constness-pointer-and-reference-members)) |
| Member functions | `mutable` applies only to data members |

A `mutable` member of class type may have its non-const member functions called inside const functions (e.g. `note.append("x")` on a `mutable std::string`).

**Caching (lazy evaluation) with `mutable`:**

```cpp
class Polygon
{
    double m_width{}, m_height{};
    mutable std::optional<double> m_cachedArea{};   // hidden bookkeeping
public:
    double area() const
    {
        if (!m_cachedArea) m_cachedArea = m_width * m_height;   // computed once
        return *m_cachedArea;
    }
    void setWidth(double w) { m_width = w; m_cachedArea.reset(); }   // invalidate
};
```

Whether the cache is filled or empty, the caller sees the same value, so `area()` stays logically const.

> [!IMPORTANT]
> Every function that changes the real data must invalidate the cache.

### Const, Mutable, and Thread Safety
- The C++ standard library guarantees that calling const member functions on the same object from several threads at once is **race-free**. It assumes const functions only **read**. Your own types are expected to keep the same promise; this is often summarized as **"const means thread-safe"**.
- A `mutable` member breaks that assumption: two threads in the same const function can both **write** it, which is a data race and therefore undefined behavior.

> [!WARNING]
> The caching `Polygon` above is **not** thread-safe.

**Fix ("M&M rule": `mutable` and mutex go together):**
- Protect the mutable state with a **`mutable std::mutex`**. `lock()` is a non-const function, so the mutex itself must be `mutable` to be locked inside a const member function.
- For a single counter or flag, a **`mutable std::atomic<T>`** is enough.

```cpp
mutable std::mutex m_mutex{};
double area() const
{
    std::lock_guard<std::mutex> lock{ m_mutex };   // OK: m_mutex is mutable
    if (!m_cachedArea) m_cachedArea = m_width * m_height;
    return *m_cachedArea;
}
```

> [!NOTE]
> `std::mutex` is neither copyable nor movable, so a class with a mutex member loses its implicit copy and move operations. They must be written by hand if needed.

### Constexpr in the Class Context (Summary)
Every const-like qualifier a class can use, and where each is covered in depth:

| Declaration | Meaning | Details |
|---|---|---|
| `const int m_id;` | Per-object constant | [Const Member Variables](#const-member-variables-const-non-static-data-members) |
| `constexpr int m_x;` | **Error**: only `static` data members can be `constexpr` | [Only Static Members May Be `constexpr`](#only-static-members-may-be-constexpr) |
| `static const int s_a{ 1 };` | Class-wide constant; in-class init only for integral/enum | [Chapter 15](../15_More_on_Classes/Readme.md#initialization-of-static-member-variables-inside-the-class-definition) |
| `static constexpr double s_b{};` | Class-wide compile-time constant of any literal type | [Chapter 15](../15_More_on_Classes/Readme.md#initialization-of-static-member-variables-inside-the-class-definition) |
| `static constinit inline int s_c;` | Class-wide, compile-time initialized, still mutable (C++20) | [F_Constexpr_functions, Section 3](../F_Constexpr_functions/Readme.md#3--constinit-and-compile-time-variable-initialization-c20) |
| `constexpr Account(...)` | Constexpr constructor: makes the class a literal type | [Section 15](#15-constexpr-aggregates-and-classes) |
| `consteval Account(...)` | Compile-time-only constructor (C++20) | [Section 15](#consteval-constructors-c20) |
| `constexpr ~Account()` | Constexpr destructor (C++20): compile-time RAII | [Chapter 15](../15_More_on_Classes/Readme.md#constexpr-destructors-since-c20) |
| `int get() const` | Const member function: callable on const objects | [Const Member Functions](#const-member-functions) |
| `constexpr int get() const` | Constexpr **and** const: callable on `constexpr` objects at compile-time | [Section 15](#constexpr-constructors-and-member-functions) |
| `constexpr void set(int)` | Constexpr but **not** const (C++14+): usable on non-const objects, including objects created during constant evaluation | [Constexpr Member Functions Are Not Implicitly Const](#constexpr-member-functions-are-not-implicitly-const-since-c14) |
| `constexpr Account a{ ... };` | Constexpr object: implicitly `const`, so only `const` (and `static`) member functions can be called | [Section 15](#constexpr-constructors-and-member-functions) |

```cpp
class Account
{
    const int m_id;
    int m_balance{};
public:
    static constexpr double s_rate{ 0.05 };
    constexpr Account(int id, int balance) : m_id{ id }, m_balance{ balance } {}
    constexpr int balance() const { return m_balance; }           // const + constexpr
    constexpr void deposit(int amount) { m_balance += amount; }   // constexpr, NOT const
};
constexpr Account fixed{ 7, 500 };
// fixed.deposit(1);   // ERROR: passing 'const Account' as 'this' argument discards qualifiers
```

**Class-specific constexpr traps** (all in [Section 15](#15-constexpr-aggregates-and-classes)):
- `= default` constructors are `constexpr` automatically (no keyword needed).
- A `mutable` member of a `constexpr` object cannot be read at compile-time.
- A `static constexpr` member of the class's own type needs an out-of-class `inline constexpr` definition.
- Literal-type rules: `constexpr` destructor, `constexpr` constructor (or aggregate), no `volatile` members, no virtual bases.

**Full coverage of `constexpr` elsewhere:**

| Topic | Where |
|---|---|
| `constexpr` variables, constant expressions, compile-time UB detection, `inline constexpr` | [Chapter 5, Section 2](../5_Constants_and_Strings/Readme.md#2--compile-time-programming-and-constexpr) |
| `constexpr` references and pointers | [Chapter 12](../12_References_and_Pointers/Readme.md#constexpr-pointers) |
| `constexpr`/`consteval` functions, `if constexpr`, lambdas, `constinit`, transient allocation | [F_Constexpr_functions](../F_Constexpr_functions/Readme.md) |
| `std::vector` and `constexpr` (inside functions only) | [Chapter 16](../16_Dynamic_arrays_std_vector/Readme.md) |
| `std::array` as the compile-time container | [Chapter 17](../17_Fixed-size_arrays_std_array_n_C-style_arrays/Readme.md) |
| `constexpr` narrowing rules, `constexpr` initializers, `constexpr auto` / `decltype` deduction | [Chapter 10](../10_TypeConversion_TypeAliases_TypeDeduction/Readme.md) |
| `if constexpr` in templates, non-type template parameters, variable templates, TMP | [Chapter 11](../11_Function_Overloading_and_Function_Templates/Readme.md) |
| `constexpr` enums, structs, aggregates, layout checks (`sizeof`/`offsetof`) | [Chapter 13](../13_Enums_and_Structs/Readme.md) |
| `constexpr` destructors, `static constexpr` members | [Chapter 15](../15_More_on_Classes/Readme.md) |
| Iterators, algorithms, ranges, iterator invalidation at compile time | [Chapter 18](../18_Iterators_%28_Under_Construction_%29_/Readme.md#iterators-and-constexpr-c14--c20) |
| `new`/`delete` at compile time (transient allocation) | [Chapter 19](../19_Dynamic_Allocation_%28_Under_Construction_%29_/Readme.md#new-and-delete-at-compile-time-c20) |
| Function pointers, recursion limits, compile-time-tested argument parsing | [Chapter 20](../20_Functions/Readme.md#function-pointers-and-constexpr) |
| `constexpr` operators, comparisons, `<=>`, subscript, functors, typecasts, assignment | [Chapter 21](../21_Operator_Overloading/Readme.md) |
| `constexpr` move semantics, `unique_ptr` (C++23), `shared_ptr` (C++26), `constinit` | [Chapter 22](../22_Move_Semantics_n_Smart_Pointers/Readme.md#constexpr-and-move-semantics-c11--c20) |
| Composition, aggregation, association, containers, `initializer_list` | [Chapter 23](../23_Object_Relationships/Readme.md#composition-and-constexpr) |
| Derived constructors, construction order, aggregates with bases, MI, mixins, EBO | [Chapter 24](../24_Inheritance/Readme.md#constexpr-constructors-in-derived-classes) |
| `constexpr` virtual functions and destructors, `dynamic_cast`/`typeid`, CRTP vs virtual | [Chapter 25](../25_Virtual_Functions/Readme.md#constexpr-virtual-functions-c20) |
| `constexpr` class templates, NTTPs, specializations with `if constexpr` | [Chapter 26](../26_Templates_and_Classes/Readme.md) |
| `noexcept` and `constexpr`, `throw` in `constexpr` functions, C++26 `constexpr` exceptions | [Chapter 27](../27_Exceptions/Readme.md#exceptions-and-constexpr) |
| Interview summaries for every chapter above | [Interview_Ready_Notes](../../Interview_Ready_Notes/) |

### 📁 Code Examples
- [`1_const_object_example.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/1_const_object_example.cpp) — ⚠️ Intentional compile errors: demonstrates what's disallowed on const objects
- [`2_const_member_function_example.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/2_const_member_function_example.cpp) — Const member functions: what they can/cannot do
- [`3_obj_via_const_ref.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/3_obj_via_const_ref.cpp) — Passing const objects via const reference
- [`4_const_member_function_overloading.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/4_const_member_function_overloading.cpp) — Overloading const vs non-const member functions
- [`5_mutable_data_members.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/5_mutable_data_members.cpp) — Using the `mutable` keyword to allow state updates inside `const` member functions
- [`6_mutable_date_misuse.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/6_mutable_date_misuse.cpp) — Misuse example: a `mutable` `day` changes on a `const Date`, both directly and through a `const` member function, while `year` and `month` stay locked
- [`7_const_default_initialization.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/7_const_default_initialization.cpp) — When `const T obj;` compiles without an initializer: user-provided ctor or default member initializers; `= default` doesn't count; `{}` always works
- [`8_constness_during_construction_destruction.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/8_constness_during_construction_destruction.cpp) — Constructor and destructor of a const object modify members; constness lasts only between them
- [`9_static_member_functions_cannot_be_const.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/9_static_member_functions_cannot_be_const.cpp) — Static member functions have no `this`, so they can't be const, yet const objects may call them
- [`10_forcing_const_overload_as_const.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/10_forcing_const_overload_as_const.cpp) — Which overload a const/non-const object picks, and forcing the const one with `std::as_const` or `static_cast<const T&>`
- [`11_avoid_const_nonconst_duplication.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/11_avoid_const_nonconst_duplication.cpp) — Meyers idiom: the non-const overload reuses the const one via `std::as_const` + `const_cast`; C++23 deducing `this` shown in comments
- [`12_const_cast_this_legal_vs_ub.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/12_const_cast_this_legal_vs_ub.cpp) — `const_cast<T*>(this)` is legal on a non-const object and UB on an object created const
- [`13_shallow_constness_pointer_members.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/13_shallow_constness_pointer_members.cpp) — A const member function modifies data through raw pointer, reference, and `unique_ptr` members; `std::vector` is deep-const; `propagate_const` fixes it
- [`14_return_by_const_value_inhibits_move.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/14_return_by_const_value_inhibits_move.cpp) — Tracer output proves `const T` return values are copy-assigned while plain `T` return values are move-assigned
- [`15_constexpr_member_not_implicitly_const.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/15_constexpr_member_not_implicitly_const.cpp) — Since C++14, `constexpr` member functions aren't implicitly const; a non-const constexpr function modifies members at compile time
- [`16_cv_qualified_member_functions.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/16_cv_qualified_member_functions.cpp) — Four overloads (plain, `const`, `volatile`, `const volatile`) chosen by the object's cv-qualification
- [`17_mutable_restrictions.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/17_mutable_restrictions.cpp) — `mutable` is rejected on static, const, and reference members and on functions; mutable class-type members allow non-const calls
- [`18_mutable_cache_lazy_evaluation.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/18_mutable_cache_lazy_evaluation.cpp) — A `mutable std::optional` cache inside a const getter, with invalidation when the real data changes
- [`19_mutable_mutex_thread_safety.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/19_mutable_mutex_thread_safety.cpp) — "M&M rule": 8 threads call a const getter on one shared object, protected by a `mutable std::mutex` and a `mutable std::atomic` counter
- [`20_const_member_variable_initialization.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/20_const_member_variable_initialization.cpp) — Const member variables as per-object constants: default member initializer vs member initializer list, no assignment in the constructor body, still const in non-const objects, non-static `constexpr` rejected
- [`21_const_member_deleted_default_ctor.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/21_const_member_deleted_default_ctor.cpp) — A const member without an initializer deletes the implicit default constructor; aggregates with const members accept `{1, 2}` and `{}` but not `Point q;`
- [`22_const_member_disables_assignment_and_move.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/22_const_member_disables_assignment_and_move.cpp) — Copy construction works, but assignment, `std::swap`, `vector::erase` and `std::sort` fail; "moving" a `const std::string` member leaves the source string intact because it was copied
- [`23_const_member_alternatives.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/23_const_member_alternatives.cpp) — Core Guidelines C.12 alternative (private non-const member + getter) stays sortable and swappable; `static constexpr` class-wide constant; `int* const` vs `const int*` members
- [`24_constexpr_in_class_context.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/24_constexpr_in_class_context.cpp) — One `Account` class using every qualifier side by side: `const` member, rejected non-static `constexpr` member, `static const`/`static constexpr`/`static constinit` members, `constexpr` constructor, `constexpr const` vs `constexpr` non-const member functions, and a `constexpr` object
- [`25_const_in_signature_override_and_ref_qualifiers.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_3_Const_class_objects_n_const_member_functions/25_const_in_signature_override_and_ref_qualifiers.cpp) — A missing `const` hides instead of overriding (and `override` catches it); `const &` / `&&` getters; deleting `const &&`; `const noexcept` getters

---

## 4. Public and Private Members, Access Specifiers, and Access Functions

- **Member access**: Each member of a class type has a property called an **access level** that determines who can access that member.
- C++ has three different access levels: `public`, `private`, and `protected`.

- The members of a `struct` are **public by default**. Public members can be accessed by other members of the class type, and by the public.
- The term "the public" means outside of the members of a given class type. This includes non-member functions too.

- The members of a `class` are **private by default**. Private members can be accessed by other members of the class, but **can not be accessed by the public**.
- **A class with private members is no longer an aggregate**, and therefore can no longer use aggregate initialization.

- We can explicitly set the access level of our members by using an **access specifier**. C++ provides three access specifiers: `public:`, `private:`, and `protected:`.

### Access Level Summary

| Access Level | Access Specifier | Member Access | Derived Class Access | Public Access |
|:------------:|:----------------:|:-------------:|:--------------------:|:-------------:|
| Public       | `public:`        | yes           | yes                  | yes           |
| Protected    | `protected:`     | yes           | yes                  | no            |
| Private      | `private:`       | yes           | no                   | no            |

### Access Level Best Practices for Structs and Classes
- **Classes should generally make member variables private (or protected), and member functions public.**
- **Structs should generally avoid using access specifiers** (all members will default to public) to keep structs to be aggregates.

### Access Levels Work on a Per-class Basis
- A member function can also **directly access the private members of ANY other object of the same class type** that is in scope.

- Structs inherit from other class types **publicly** and classes inherit **privately**.

### Conditions to be an Aggregate (C++20 — Most Current Rules)

1. **No** private or protected non-static data members.
2. **No** user-declared constructors (including `= default` and `= delete` in C++20).
3. **No** virtual functions.
4. **No** virtual, private, or protected base classes.
   *(C++11: no base classes at all; C++17+ relaxed to allow public non-virtual base classes.)*

> [!IMPORTANT]
> **`"user-declared"` vs. `"user-provided"` — how the constructor rule evolved across standards:**
>
> | Standard | Rule | Effect of `= default` |
> |---|---|---|
> | C++11 / 14 / 17 | No user-**provided** constructors | `Foo() = default;` → **still an aggregate** ✅ |
> | C++20 | No user-**declared** constructors | `Foo() = default;` → **no longer an aggregate** ❌ |
>
> A **user-provided** constructor is user-declared AND not explicitly defaulted/deleted on its first declaration.
> In C++20, the rule was tightened: even `= default` and `= delete` prevent aggregate status.
>
> **Practical rule for learncpp:** avoid *any* constructor in structs to keep them aggregates across all standards.

- A class with private members or user-declared constructors **is no longer an aggregate**.
- Therefore, the class **cannot use aggregate initialization**.
- In such cases, brace initialization will attempt to call a matching constructor.
- If a constructor taking `std::initializer_list` is defined, **it will take precedence over other constructors**.

```cpp
struct A { int x; int y; };             // ✅ aggregate  -- A a{10, 20}; OK
struct B { private: int x; int y; };    // ❌ NOT aggregate (private members)
struct C { C() = default; };            // ❌ NOT aggregate in C++20 (user-declared ctor)
struct D { virtual void f(); };         // ❌ NOT aggregate (virtual function)
class  E { public: int x; int y; };    // ✅ IS aggregate (class keyword, but public + no ctors)
```

### Access Functions
- An **access function** is a trivial public member function whose job is to retrieve or change the value of a private member variable.

**Getters** (also sometimes called accessors):
- Public member functions that return the value of a private member variable.
- Getters are **usually made `const`**.

**Setters** (also sometimes called mutators):
- Public member functions that set the value of a private member variable.

**Getters should return by value or by const lvalue reference:**
- Getters should provide **"read-only" access** to data. Therefore, the best practice is that they should return by either **value** (if making a copy of the member is inexpensive) or by **const lvalue reference** (if making a copy of the member is expensive).

### 📁 Code Examples for Section 4
- [`1_class_not_aggregate.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_4_Public_n_private_members_n_access_specifiers/1_class_not_aggregate.cpp) — Class with private members loses aggregate status; brace initialization calls constructor
- [`2_access_level_on_per_class.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_4_Public_n_private_members_n_access_specifiers/2_access_level_on_per_class.cpp) — Access levels work per-class: member functions can access private members of other objects of the same type
- [`3_struct_vs_class_aggregate.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_4_Public_n_private_members_n_access_specifiers/3_struct_vs_class_aggregate.cpp) — struct ≠ aggregate: shows both `struct` and `class` as aggregates and non-aggregates; all 4 aggregate conditions demonstrated

---

## 5. Member Functions Returning References to Data Members

- A member function returning a reference should return **a reference of the same type** as the data member being returned, to avoid unnecessary conversions.

### Rvalue Implicit Objects and Return by Reference
- An rvalue object is **destroyed at the end of the full expression** in which it is created. Any references to members of the rvalue object are **left dangling** at that point.
- A reference to a member of an rvalue object can **only be safely used within the full expression** where the rvalue object is created.

- **Prefer to use the return value of a member function that returns by reference immediately**, to avoid issues with dangling references when the implicit object is an rvalue.
- **Do not return non-const references to private data members.**
- **Const member functions can't return non-const references to data members.**

### 📁 Code Examples
- [`1_rvalue_return.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_5_Member_functions_returning_references_to_data_members/1_rvalue_return.cpp) — Dangling reference risk when returning references from rvalue implicit objects

---

## 6. Encapsulation (The Benefits of Data Hiding)

### Interface / Class Interface / Public Interface
- Defines how a user of the class type will interact with objects of the class type.
- Because only public members can be accessed from outside of the class type, the public members of a class type form its **interface**.
- For this reason, an interface composed of public members is sometimes called a **public interface**.
- An interface is an **implicit contract** between the author of a class and the user of a class.
- **If an existing interface is ever changed, any code that uses it may break.** Therefore, it is important to ensure the interfaces for our class types are **well-designed and stable** (don't change much).

### Implementation
- The **implementation** of a class type consists of the code that actually makes the class behave as intended. This includes both the member variables that store data, and the bodies of the member functions that contain the program logic and manipulate the member variables.

### Data Hiding / Abstraction
- Is a technique used to enforce the **separation of interface and implementation** by hiding (making inaccessible) the implementation of a program-defined data type from users.
- Data hiding in C++ is done by **making data members private and member functions public**, so that the user can call them.
- **Structs, on the other hand, should not use data hiding**, as having non-public members prevents them from being treated as aggregates.

### Encapsulation
- The **bundling of data and functions** in an enclosing container where the functions operate on instances of that data.
- **Encapsulation is a pre-requisite for data hiding.**

- Data hiding makes classes easier to use, and reduces complexity by providing public interface to operate on the object of the class.
- **Data hiding allows us to maintain invariants.**

### Class Invariants

**Class invariants** are conditions that **must be true throughout the lifetime of an object** in order for the object to stay in a valid state.
- If an invariant is violated, the object is in an **invalid state**; further use may cause undefined behavior or logic errors.

**Concrete examples of class invariants:**

| Class | Invariant |
|---|---|
| `BankAccount` | `balance >= 0` (negative balance is invalid) |
| `Rectangle` | `width > 0 && height > 0` |
| `RGB` | `0 <= red <= 255`, `0 <= green <= 255`, `0 <= blue <= 255` |
| `Fraction` | `denominator != 0` |
| `SortedVector` | elements must remain sorted at all times |

Structs **cannot** enforce invariants because all members are public — anyone can set `Fraction.denominator = 0` directly. Classes enforce invariants through:
1. **Private data members** — external code cannot modify them directly.
2. **Constructors** that validate initial values before storing them.
3. **Setters** that validate new values before accepting them.

```cpp
// BAD: struct with no invariant protection
struct Fraction { int num; int denom; };
Fraction f{1, 0};  // compiles fine -- denom=0, invariant broken immediately!

// GOOD: class that enforces its invariant
class Fraction {
    int num, denom;
public:
    Fraction(int n, int d) {
        if (d == 0) throw std::invalid_argument("denom cannot be 0");
        num = n; denom = d;
    }
};
```

### Invariant Lifecycle: Establish → Maintain → Never Externally Observable Broken

> [!IMPORTANT]
> - **Constructor ESTABLISHES the invariant.** Its job is to bring the object into a valid state from the start. If that is impossible (e.g., invalid arguments), it should throw an exception.
> - **Member functions MAINTAIN the invariant.** Every public member function must leave the object in a valid state when it returns.
> - **The invariant must hold between any two consecutive public function calls** on the object.

### Invariants Can Be Temporarily Broken *Inside* a Member Function (This Is Normal)

> [!NOTE]
> During the execution of a member function, the object may be in an **intermediate state** where the invariant is momentarily violated. This is acceptable as long as the invariant is fully **restored before the function returns**.
> The key rule: the invariant is **never externally observable as broken**.
>
> Example: a `swap()` that temporarily holds both values in one place before assigning the other.

### Invariants vs. Preconditions vs. Postconditions

| Concept | When It Must Hold | Who Is Responsible |
|---|---|---|
| **Precondition** | *Before* a function is called | The **caller** |
| **Postcondition** | *After* a function returns | The **function** |
| **Class invariant** | Throughout the **entire lifetime** of the object | The **class** (constructor + all member functions) |

```cpp
// Precondition:  withdraw(amount) requires amount > 0  (caller's responsibility)
// Postcondition: after deposit(x), balance == old_balance + x
// Invariant:     balance >= 0  (must hold after EVERY public operation, always)
```

> [!TIP]
> These are complementary: preconditions and postconditions describe **function contracts**; invariants describe **object-level correctness constraints**.

### Aggregate vs. Class Invariant — The Design Connection

| Design | When to Use | Initialization |
|---|---|---|
| **Aggregate** (simple data, public members) | Members can be freely set without breaking validity | Direct `{}` initialization |
| **Encapsulated class** (invariants matter) | State must be protected to remain valid | Constructor + member functions |

```cpp
// Aggregate: almost any x/y is valid -- little or no invariant
struct Point { int x; int y; };

// Encapsulated: invariant requires 0 <= r,g,b <= 255
class RGB {
    int r, g, b;
public:
    RGB(int r, int g, int b) {
        if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255)
            throw std::invalid_argument("Invalid RGB");
        this->r = r; this->g = g; this->b = b;
    }
};
```

- **Data hiding allows us to do better error detection (and handling).**
- **Data hiding makes it possible to change implementation details without breaking existing programs.**

### Classes with Interfaces are Easier to Debug
- If everyone is able to set the member variable directly, tracking down which piece of code actually modified the member variable to the wrong value can be **difficult**.
- This can involve breakpointing every statement that modifies the member variable — and there can be lots of them.
- However, **if a member can only be changed through a single member function**, then you can simply breakpoint that single function and watch as each caller changes the value. This can make it much easier to determine who the culprit is.

- **Prefer a member function** when the function needs access to private (or protected) data that should not be exposed.
- **Prefer a non-member function** otherwise (especially for functions that do not modify the state of the object).

### 📁 Code Examples for Section 6
- [`1_invariant_issue.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_6_Encapsulation/1_invariant_issue.cpp) — Problem: struct with no invariant enforcement
- [`2_data_hiding_solution_invariant_issue.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_6_Encapsulation/2_data_hiding_solution_invariant_issue.cpp) — Solution: data hiding enforces invariants
- [`3_data_hiding_solution_invariant_issue.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_6_Encapsulation/3_data_hiding_solution_invariant_issue.cpp) — Extended data hiding solution
- [`4_interface_should_not_break_code.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_6_Encapsulation/4_interface_should_not_break_code.cpp) — Stable interface: implementation changes without breaking callers
- [`5_interface_should_not_break_code.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_6_Encapsulation/5_interface_should_not_break_code.cpp) — Further interface stability example
- [`6_prefer_non_member_function.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_6_Encapsulation/6_prefer_non_member_function.cpp) — When to prefer non-member functions over member functions
- [`7_invariant_lifecycle.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_6_Encapsulation/7_invariant_lifecycle.cpp) — Invariant lifecycle: constructor establishes, member functions maintain; precondition/postcondition/invariant distinction with BankAccount and Fraction
- [`8_temporary_invariant_break.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_6_Encapsulation/8_temporary_invariant_break.cpp) — Invariants can be temporarily broken inside a member function (SortedArray insert): the broken state is never externally observable

---

## 7. Introduction to Constructors

### Constructors
- A **constructor** is a special member function that is **automatically called after a class type object is created**.
- Many new programmers are confused about whether constructors create the objects or not. **They do not** — the compiler sets up the memory allocation for the object prior to the constructor call. The constructor is then called on the **uninitialized object**.
- However, if a matching constructor cannot be found for a set of initializers, the compiler will error. So while constructors don't create objects, **the lack of a matching constructor will prevent creation of an object**.

Beyond determining how an object may be created, constructors generally perform two functions:
- They typically perform **initialization of any member variables** (via a member initialization list).
- They may perform other **setup functions** (via statements in the body of the constructor). This might include things such as error checking the initialization values, opening a file or database, etc.

- After the constructor finishes executing, we say that the object has been **"constructed"**, and the object should now be in a **consistent, usable state**.

### Naming Constructors
- **Constructors must have the same name as the class** (with the same capitalization). For template classes, this name excludes the template parameters.
- **Constructors have no return type** (not even `void`).
- Constructors are typically part of the interface for your class. So, they are **usually public**.

### Constructor Implicit Conversion of Arguments
- The compiler will perform **implicit conversion of arguments** in a function call (if needed) in order to match a function definition where the parameters are a different type.

### Constructors Should Not Be Const
- A constructor needs to be able to initialize the object being constructed — therefore, **a constructor must not be `const`**.

### Constructors vs Setters
- **Constructors** are designed to **initialize an entire object** at the point of instantiation.
- **Setters** are designed to **assign a value to a single member** of an existing object.

### 📁 Code Examples
- [`1_constructors_example.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_7_Introduction_to_constructors/1_constructors_example.cpp) — Basic constructor usage: initialization, naming rules, no return type

---

## 8. Constructor Member Initializer Lists

### Member Initialization via a Member Initialization List
- To have a constructor initialize members, we do so using a **member initializer list** (often called a "member initialization list").
- **Do not confuse** this with the similarly named "initializer list" that is used to initialize aggregates with a list of values.
- You **must use a direct form of initialization** here (preferably using braces, but parentheses works as well) — **using copy initialization (with an equals) does not work here**. Also note that the member initializer list **does not end in a semicolon**.

```cpp
class Fraction
{
    int m_num;
    int m_den;
public:
    Fraction(int num, int den)
        : m_num{ num }   // member initializer list
        , m_den{ den }   // comma-separated, no semicolon at end
    {}
};
```

### Member Initialization Order
- **The members in a member initializer list are always initialized in the order in which they are defined inside the class** (not in the order they are defined in the member initializer list).
- It's also a good idea to **avoid initializing members using the value of other members** (if possible). That way, even if you do make a mistake in the initialization order, it shouldn't matter because there are no dependencies between initialization values.

### Member Initializer List vs Default Member Initializers and Constructor Function Body
Members can be initialized in a few different ways:
- If a member is **listed in the member initializer list**, that initialization value is used.
- Otherwise, if the member has a **default member initializer**, that initialization value is used.
- Otherwise, the member is **default-initialized**.

This means that if a member has both a default member initializer and is listed in the member initializer list for the constructor, **the member initializer list value takes precedence**.

```cpp
class MyClass
{
    int m_x{ 5 };        // default member initializer
public:
    MyClass(int x) : m_x{ x } {}  // MIL takes precedence over default
};
// MyClass obj{ 10 }; => m_x is 10, not 5
```

- The statements in the body of the constructor execute **after** the member initializer list has executed.
- Once the member initializer list has finished executing, the object is considered **initialized**.
- Once the function body has finished executing, the object is considered **constructed**.
- **Prefer using the member initializer list to initialize your members over assigning values in the body of the constructor.**

### Detecting and Handling Invalid Arguments to Constructors
- Inside the body of the constructor, we can use statements, so we have more options for detecting and handling errors. This is a good place to `assert` or `static_assert` that the arguments passed in are semantically valid, but that **doesn't actually handle runtime errors in a production build**.

- In such constructor failure cases, **throwing an exception is a good idea**.
- If exceptions aren't possible or desired, instead of letting the user create the class directly, **provide a function that either returns an instance of the class or something that indicates failure**. A `createObject()` function returns a `std::optional<Fraction>` that optionally contains a valid Object.

```cpp
std::optional<Fraction> makeFraction(int num, int den)
{
    if (den == 0) return {};        // return empty optional on failure
    return Fraction{ num, den };    // return valid object on success
}
```

### 📁 Code Examples
- [`1_member_initialization_order.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_8_Constructor_member_initializer_lists/1_member_initialization_order.cpp) — ⚠️ Demonstrates that MIL initializes in declaration order (intentional `-Wreorder` warning)
- [`2_member_initializer_list_default_member_initializer_list.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_8_Constructor_member_initializer_lists/2_member_initializer_list_default_member_initializer_list.cpp) — MIL vs default member initializer precedence
- [`3_constructor_failure_handle.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_8_Constructor_member_initializer_lists/3_constructor_failure_handle.cpp) — Handling invalid arguments in constructors using exceptions / `std::optional`

---

## 9. Default Constructors and Default Arguments

- A **default constructor** is a constructor that **accepts no arguments**.

### Value Initialization vs Default Initialization for Class Types
- If a class type has a default constructor, both value initialization and default initialization will call the default constructor.
- **Prefer value initialization over default initialization for all class types.**

### Constructors with Default Arguments
- As with all functions, the **rightmost parameters** of constructors can have default arguments.
- **If all of the parameters in a constructor have default arguments, the constructor is a default constructor** (because it can be called with no arguments).

### Overloaded Constructors
- A corollary of the above is that **a class should only have one default constructor**. If more than one default constructor is provided, the compiler will be unable to disambiguate which should be used.

### An Implicit Default Constructor
- If a non-aggregate class type object has **no user-declared constructors**, the compiler will generate a **public default constructor**.
- So that the class can be value or default initialized.

### Using `= default` to Generate an Explicitly Defaulted Default Constructor
- We can instead tell the compiler to generate a default constructor for us. This constructor is called an **explicitly defaulted default constructor**. It can be generated by using the `= default` syntax.

```cpp
class MyClass
{
    int m_x{};
public:
    MyClass() = default;  // explicitly defaulted default constructor
    MyClass(int x) : m_x{ x } {}
};
```

- **If we have any user-defined constructor (other than default constructor), an implicit default constructor would not normally be generated.**
- **Prefer an explicitly defaulted default constructor (`= default`) over a default constructor with an empty body.**

### Explicitly Defaulted Default Constructor vs Empty User-defined Constructor
- When value initializing a class, if the class has a **user-defined default constructor**, the object will be **default initialized**.
- If the class has a default constructor that is **not user-provided** (that is, a default constructor that is either implicitly defined, or defined using `= default`), the object will be **zero-initialized before being default initialized**.
- **Practical implication:** with `= default` or implicit constructor + value-init (`MyClass obj{}`), members without initializers will be **zero-initialized** (e.g., `int` members = 0). With a user-provided default constructor + value-init, members without explicit initialization in the constructor body or member initializer list are **left uninitialized**.

- Only create a default constructor **when it makes sense**.

### 📁 Code Examples
- [`1_different_types_of_default_constructors.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_9_Default_constructors_n_default_arguments/1_different_types_of_default_constructors.cpp) — Implicit, explicit `= default`, and user-defined default constructors
- [`2_empty_constor_vs_default_constor.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_9_Default_constructors_n_default_arguments/2_empty_constor_vs_default_constor.cpp) — Zero-init difference: `= default` vs empty user-defined constructor
- [`3_when_compiler_wont_give_implicit_default_constor.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_9_Default_constructors_n_default_arguments/3_when_compiler_wont_give_implicit_default_constor.cpp) — ⚠️ Intentional compile error: user-defined constructor suppresses implicit default constructor

---

## 10. Delegating Constructors

- Constructors are allowed to call other functions, including other member functions of the class.
- **Constructors should not be called directly from the body of another function.** Doing so will either result in a compilation error, or will direct-initialize a temporary object.
- If you do want a temporary object, **prefer list-initialization** (which makes it clear you are intending to create an object).

### Delegating Constructors
- Constructors are allowed to **delegate** (transfer responsibility for) initialization to another constructor from the same class type. This process is sometimes called **constructor chaining** and such constructors are called **delegating constructors**.

```cpp
class MyClass
{
    int m_x{}, m_y{}, m_z{};
public:
    MyClass(int x, int y, int z) : m_x{x}, m_y{y}, m_z{z} {} // non-delegating
    MyClass(int x, int y) : MyClass{ x, y, 0 } {}             // delegates to above
    MyClass(int x)        : MyClass{ x, 0, 0 } {}             // delegates to above
    MyClass()             : MyClass{ 0, 0, 0 } {}             // delegates to non-delegating
};
```
- **First**, a constructor that delegates to another constructor **cannot have any member initializers in its member initializer list** — delegation and member initialization are **mutually exclusive in the MIL**. However, the constructor body can still contain statements. So your constructors can delegate or initialize (via MIL), **but not both**.
- **Second**, it's possible for one constructor to delegate to another constructor, which delegates back to the first constructor. This forms an **infinite loop**, and will cause your program to **run out of stack space and crash**. You can avoid this by ensuring all of your constructors resolve to a **non-delegating constructor**.
- If you have multiple constructors, consider whether you can use delegating constructors to **reduce duplicate code**.

### Reducing Constructors Using Default Arguments
- Members for which the user **must** provide initialization values should be defined **first** (and as the **leftmost** parameters of the constructor). Members for which the user can optionally provide initialization values (because the default values are acceptable) should be defined **second** (and as the **rightmost** parameters of the constructor).

### 📁 Code Examples
- [`1_delegating_constructor.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_10_Delegating_constructors/1_delegating_constructor.cpp) — Delegating constructors: chaining constructors to reduce duplicate initialization code

---

## 11. Temporary Class Objects

- A **temporary object** (sometimes called an **anonymous object** or an **unnamed object**) is an object that has **no name** and exists only for the **duration of a single expression**.
- Creating temporary objects via direct initialization.

### Temporary Objects and Return by Value
- When a function returns by value, the object that is returned is a **temporary object** (initialized using the value or object identified in the return statement).

### `static_cast` vs Explicit Instantiation of a Temporary Object
- `static_cast<int>(c)` returns a temporary `int` that is **direct-initialized** with the value of `c`. `int { c }` creates a temporary `int` that is **list-initialized** with the value of `c`. Either way, we get a temporary `int` initialized with the value of `c`, which is what we want.

- **Prefer `static_cast` when converting to a fundamental type**, and a **list-initialized temporary when converting to a class type**.

- **Prefer `static_cast` to create a temporary object** when any of the following are true:
  - We need to perform a **narrowing conversion**.
  - We want to make it really obvious that we're converting to a type that will result in some different behavior (e.g. a `char` to an `int`).
  - We want to use direct-initialization for some reason (e.g. to avoid list constructors taking precedence).

- **Prefer creating a new object (using list initialization)** to create a temporary object when any of the following are true:
  - We want to use list-initialization (e.g. for the protection against narrowing conversions, or because we need to invoke a list constructor).
  - We need to provide additional arguments to a constructor to facilitate the conversion.

### 📁 Code Examples
- [`1_temp_object.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_11_Temporary_class_objects/1_temp_object.cpp) — Creating and using temporary (anonymous) objects
- [`2_temp_object_on_return.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_11_Temporary_class_objects/2_temp_object_on_return.cpp) — Temporary objects created on function return by value
- [`3_static_cast_vs_explicit_instantiate_temp_obj.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_11_Temporary_class_objects/3_static_cast_vs_explicit_instantiate_temp_obj.cpp) — `static_cast` vs list-initialized temporary: when to use which

---

## 12. Introduction to the Copy Constructor

### The Copy Constructor
- A **copy constructor** is a constructor that is used to **initialize an object with an existing object of the same type**.
- C++ will create a public **implicit copy constructor** for you. By default, the implicit copy constructor will do **memberwise initialization**. This means each member will be initialized using the corresponding member of the class passed in as the initializer.
- We know that **access controls work on a per-class basis** (not a per-object basis). This means the member functions of a class can access the private members of any class object of the same type. We use that to our advantage in the copy constructor in order to directly access the private members of the parameter object of the same type.
- **A copy constructor should not do anything other than copy an object.** This is because the compiler may optimize the copy constructor out in certain cases.
- **Copy constructors should have no side effects beyond copying.**
- **Prefer the implicit copy constructor**, unless you have a specific reason to create your own.
- If you write your own copy constructor, **the parameter should be a `const` lvalue reference**.

### Pass by Value and the Copy Constructor
- When an object is **passed by value**, the argument is copied into the parameter. When the argument and parameter are the same class type, the copy is made by **implicitly invoking the copy constructor**.

### Return by Value and the Copy Constructor
- When the return type and the return value are the same class type, the temporary object is initialized by **implicitly invoking the copy constructor**.

### Using `= default` to Generate a Default Copy Constructor
- If a class has no copy constructor, the compiler will implicitly generate one for us. If we prefer, we can explicitly request the compiler create a default copy constructor for us using the **`= default` syntax**.

### Using `= delete` to Prevent Copies
- Occasionally we run into cases where we do not want objects of a certain class to be copyable. We can prevent this by **marking the copy constructor function as deleted**, using the **`= delete` syntax**.

> [!IMPORTANT]
> **Why must a copy constructor's parameter be a reference?**
> If a copy constructor took its parameter by value (`MyClass(MyClass other)`), passing an argument would require copying it into `other`. That copy would invoke the copy constructor, which would pass by value, invoking the copy constructor again — resulting in **infinite compile-time recursion**! Therefore, C++ strictly requires copy constructors to accept their parameter by reference (almost always `const MyClass&`).

```cpp
class NoCopy
{
public:
    NoCopy() = default;
    NoCopy(const NoCopy&) = delete;  // copy constructor deleted
};
// NoCopy a;
// NoCopy b{ a }; // ERROR: copy constructor is deleted
```

- The **rule of three** is a well known C++ principle that states that if a class requires a user-defined copy constructor, destructor, or copy assignment operator, **then it probably requires all three**. In C++11, this was expanded to the **rule of five**, which adds the move constructor and move assignment operator to the list. **Not following the rule of three/rule of five is likely to lead to malfunctioning code.** We'll revisit the rule of three and rule of five when we cover dynamic memory allocation.

### 📁 Code Examples
- [`1_explicit_user_copy_constructor.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_12_Introduction_to_copy_constructor/1_explicit_user_copy_constructor.cpp) — ⚠️ Intentional compile error: demonstrates `= delete` on copy constructor preventing pass-by-value

---

## 13. Class Initialization and Copy Elision

- In modern C++, copy initialization, direct initialization, and list initialization essentially do the same thing — they initialize an object.

There are **three key differences** between the initialization forms:
- **List initialization disallows narrowing conversions.**
- **Copy initialization only considers non-explicit constructors/conversion functions.**
- **List initialization prioritizes matching list constructors over other matching constructors.**

- In constructor member initializer lists, **we can only use direct forms of initialization** (direct initialization, direct list initialization), **not copy initialization**.

### Copy Elision
- **Copy elision** is a compiler optimization technique that allows the compiler to **remove unnecessary copying of objects**. In other words, in cases where the compiler would normally call a copy constructor, the compiler is free to rewrite the code to avoid the call to the copy constructor altogether. When the compiler optimizes away a call to the copy constructor, we say the constructor has been **elided**.
- Unlike other types of optimization, **copy elision is exempt from the "as-if" rule**.
- **Copy constructors should not have side effects other than copying** — if the compiler elides the call to the copy constructor, the side effects won't execute, and the observable behavior of the program will change.
- Copy elision has two common forms: **RVO** (Return Value Optimization) — when a temporary object is returned directly, and **NRVO** (Named Return Value Optimization) — when a named local variable is returned.

### Guaranteed (Mandatory) Copy Elision (since C++17)
- In C++17 and later, copy elision when initializing an object from a prvalue (such as returning an unmaterialized temporary object via RVO) is **MANDATORY and guaranteed by the language standard**, not merely an optional compiler optimization.
- Because no copy or move constructor is ever called, the class **does not even need to have an accessible copy or move constructor** for guaranteed elision to occur!
- In contrast, **Named Return Value Optimization (NRVO)** remains an *optional* optimization that compilers are permitted (but not required) to perform.

### 📁 Code Examples
- [`1_type_of_initializations.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_13_Class_initialization_n_copy_elision/1_type_of_initializations.cpp) — Copy, direct, and list initialization compared side-by-side
- [`2_unnecessary_copies.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_13_Class_initialization_n_copy_elision/2_unnecessary_copies.cpp) — How unnecessary copies arise
- [`3_copy_elision_pass_by_value_n_return_by_value.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_13_Class_initialization_n_copy_elision/3_copy_elision_pass_by_value_n_return_by_value.cpp) — Copy elision (RVO/NRVO) in pass-by-value and return-by-value scenarios

---

## 14. Converting Constructors and the `explicit` Keyword

### Converting Constructors
- A constructor that can be used to perform an implicit conversion is called a **converting constructor**.
- **By default, all constructors are converting constructors.**
- In C++98, only single-argument constructors could be converting constructors. **Since C++11 (list initialization), constructors taking multiple parameters can also act as converting constructors** when an object is initialized using a braced initializer list (e.g., `Foo f = { 1, 2.0 };`). Marking such constructors `explicit` prevents this implicit list conversion.
- **Only one user-defined conversion may be applied.**
- An implicit conversion (that would otherwise use a converting constructor) can be **made explicit at the call site** by using direct initialization or direct list initialization instead of copy initialization.

```cpp
class MyString
{
public:
    MyString(int size) {}  // converting constructor: int -> MyString
};

MyString s1 = 5;    // OK: copy init triggers implicit conversion
MyString s2{ 5 };   // OK: direct-list-init triggers implicit conversion
```

### The `explicit` Keyword
- We can use the `explicit` keyword to **tell the compiler that a constructor should not be used as a converting constructor**.
- For constructors with a separate declaration (inside the class) and definition (outside the class), the `explicit` keyword is **used only on the declaration**.
- **Explicit constructors can be used for direct and direct list initialization.**

```cpp
class MyString
{
public:
    explicit MyString(int size) {}  // NOT a converting constructor
};

MyString s1 = 5;    // ERROR: implicit conversion disallowed (copy-init)
MyString s2{ 5 };   // OK: direct-list-init allowed
MyString s3(5);     // OK: direct-init allowed
```

### Return by Value and Explicit Constructors
- When we return a value from a function, if that value does not match the return type of the function, an **implicit conversion will occur**. Just like with pass by value, **such conversions cannot use explicit constructors**.

### Best Practices for Use of `explicit`
- **The modern best practice is to make any constructor that will accept a single argument `explicit` by default.** This includes constructors with multiple parameters where most or all of them have default values.
- If such a conversion is actually desired in a particular case, it is trivial to convert the implicit conversion into an explicit definition using direct list initialization.
- If an implicit conversion between types is both semantically equivalent and performant, you can consider making the constructor non-explicit.
- **Do not make copy or move constructors explicit**, as these do not perform conversions.

### Conditionally Explicit Constructors with `explicit(bool)` (since C++20)
C++20 introduced the **`explicit(bool)`** specifier, which allows a constructor to be conditionally explicit based on a compile-time boolean expression:
- `explicit(true)` behaves identically to `explicit` (non-converting constructor).
- `explicit(false)` behaves identically to omitting `explicit` (converting constructor).
- This is widely used in standard library templates (e.g. `std::pair`, `std::optional`) where a wrapper constructor is explicit if and only if the wrapped type's constructor is explicit:

```cpp
template <typename T>
class Wrapper
{
    T m_val;
public:
    // Explicit only if T is not implicitly constructible from U
    template <typename U>
    explicit(!std::is_convertible_v<U, T>)
    Wrapper(U&& val) : m_val{ std::forward<U>(val) } {}
};
```

### 📁 Code Examples
- [`1_converting_constructors.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_14_Converting_constructors_n_explicit_keyword/1_converting_constructors.cpp) — Implicit conversion via converting constructors
- [`2_one_user_defined_conversion_required.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_14_Converting_constructors_n_explicit_keyword/2_one_user_defined_conversion_required.cpp) — Only one user-defined conversion allowed per expression
- [`3_explicit_keyword.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_14_Converting_constructors_n_explicit_keyword/3_explicit_keyword.cpp) — `explicit` keyword preventing implicit conversions
- [`4_explicit_keyword_return_by_value.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_14_Converting_constructors_n_explicit_keyword/4_explicit_keyword_return_by_value.cpp) — ⚠️ Intentional compile error: `explicit` constructor blocks implicit return conversion
- [`5_conditionally_explicit_bool.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_14_Converting_constructors_n_explicit_keyword/5_conditionally_explicit_bool.cpp) — C++20 `explicit(bool)` conditionally explicit constructors in wrapper types

---

## 15. Constexpr Aggregates and Classes

> [!NOTE]
> `constexpr` variables and constant expressions: [Chapter 5, Section 2](../5_Constants_and_Strings/Readme.md#2--compile-time-programming-and-constexpr). `constexpr` functions, `consteval`, `constinit`: [F_Constexpr_functions](../F_Constexpr_functions/Readme.md). `constexpr` in the class context, summarized: [Section 3](#3-const-class-objects-const-member-variables-and-const-member-functions) of this chapter.

### Constexpr Aggregates
- **Aggregates implicitly support `constexpr`.**
- More precisely: an aggregate is a literal type (so it can be `constexpr`) when **all of its members are literal types** and its destructor is `constexpr` (implicitly true for the compiler-generated one). An aggregate with a non-literal member (e.g. a member whose constructors are not `constexpr`, or a `volatile` member) is not.

### Constexpr Class Objects and Constexpr Constructors

### Literal Type
- Is any type for which it might be possible to create an object within a **constant expression**.
- Put another way, **an object can't be `constexpr` unless the type qualifies as a literal type**.
- **Non-aggregate does not qualify to be a literal type if its constructor isn't `constexpr`.** More precisely: a non-aggregate class needs at least **one** `constexpr` constructor that is not a copy/move constructor.
#### Nomenclature
- A **literal** and a **literal type** are **distinct** (but related) things.
- A **literal** is a constexpr value that is inserted into the source code.
- A **literal type** is a type that can be used as the type of a constexpr value.

- **A literal always has a literal type. However, a value or object with a literal type need not be a literal.**

#### Some Examples of Literal Types
- Scalar types (those holding a single value, such as fundamental types and pointers)
- Reference types
- Most aggregates
- Classes that have a `constexpr` constructor

#### Full Rules for a Class Type to Be a Literal Type (C++20)
| # | Rule | Fails when... |
|---|---|---|
| 1 | The destructor is `constexpr` (a trivial compiler-generated destructor counts) | A user-written non-`constexpr` destructor. **Before C++20**, any user-written destructor (constexpr destructors: [Chapter 15](../15_More_on_Classes/Readme.md#constexpr-destructors-since-c20)) |
| 2 | It is an aggregate, a lambda closure type, **or** has at least one `constexpr` constructor that is not a copy/move constructor | A non-aggregate whose constructors are all non-`constexpr` |
| 3 | Every non-static data member and every base class is a **non-volatile** literal type | A `volatile` member, or a member/base of non-literal type |

```cpp
class NoConstexprCtor { int m_v{}; public: NoConstexprCtor(int v) : m_v{ v } {} };
struct VolatileMember { volatile int v{ 1 }; };
struct UserDtor { ~UserDtor() {} };

// constexpr NoConstexprCtor c{ 5 };  // ERROR: ... is not literal
// constexpr VolatileMember v{};      // ERROR: ... is not literal
// constexpr UserDtor u{};            // ERROR: ... is not literal
```

- Constructors of classes with **virtual base classes** can never be `constexpr` (still true in C++26).
- Arrays of literal types are literal types.
- There is no reliable trait to test this: `std::is_literal_type` was deprecated in C++17 and removed in C++20. Test by creating a `constexpr` object.

> [!NOTE]
> **C++20 library effect:** `std::string` and `std::vector` have `constexpr` destructors (GCC 12+), so an aggregate holding a `std::string` becomes a literal type that can be used **inside** constant evaluation. A `constexpr` **variable** of it is still limited by "no heap memory may survive the evaluation" ([Chapter 5, Constexpr Strings](../5_Constants_and_Strings/Readme.md#constexpr-strings)).

### Constexpr Constructors and Member Functions
- **If you want your class to be able to be evaluated at compile-time, make your member functions and constructor `constexpr`.**
- Implicitly defined constructors are `constexpr` if they can be defined as such. ~~**Explicitly defaulted constructors must be explicitly defined as `constexpr`.**~~

> [!IMPORTANT]
> **Correction:** explicitly defaulted constructors do **not** need the `constexpr` keyword. A constructor defaulted on its first declaration (`Point() = default;`) is `constexpr` **automatically** if it can be, exactly like an implicit one. Writing `constexpr Point() = default;` is allowed and documents the intent. "If it can be" means every member and base gets a `constexpr` initialization; a member whose default constructor is not `constexpr` makes the defaulted constructor non-`constexpr`, and the class is then not a literal type (unless another `constexpr` constructor exists).

```cpp
struct Point { int x{ 1 }; int y{ 2 }; Point() = default; };   // implicitly constexpr
constexpr Point p{};                                            // OK
```

#### Member Initialization in a Constexpr Constructor
| Standard | Rule |
|---|---|
| **Before C++20** | **Every** member had to be initialized (member initializer list or default member initializer). `constexpr S() {}` with an uninitialized `int` member was an error (*"must be initialized by mem-initializer"*). |
| **C++20** | A member may be left uninitialized, as long as it is assigned **before** anything reads it during constant evaluation (*"accessing uninitialized member"* otherwise). A `constexpr` **object** still needs every member initialized. |

- **`constexpr` is part of the interface of the class**, and removing it later will break callers who are calling the function in a constant context.
- **`constexpr` members may be needed with non-constexpr/non-const objects.**
- When a `constexpr` function is evaluating in a compile-time context, **only `constexpr` functions can be called**.
- `constexpr` member functions may be `const` or non-`const`. (They were implicitly `const` in C++11; since C++14 they are not. See [Section 3](#constexpr-member-functions-are-not-implicitly-const-since-c14).)
- A `constexpr` object is implicitly `const`, so **only `const` member functions** can be called on it.
- If a member function is defined outside the class with `constexpr`, its declaration inside the class must also say `constexpr` (otherwise: *"redeclaration differs in 'constexpr' from previous declaration"*).
- `static` member functions can be `constexpr` (`Class::fn()` usable in constant expressions).
- Member function chaining through `*this` works at compile-time (C++14).

```cpp
class Counter
{
    int m_value{};
public:
    constexpr int get() const;                                   // declared constexpr...
    constexpr Counter& add(int n) { m_value += n; return *this; } // chaining
    static constexpr int twice(int x) { return 2 * x; }
};
constexpr int Counter::get() const { return m_value; }           // ...and defined constexpr
```

### Constexpr Non-const Member Functions Can Change Data Members
- A non-const member function **can modify members of non-const objects**.
- A `constexpr` member function **can be called in either runtime contexts or compile-time contexts**.

### Constexpr Functions That Return Const References (or Pointers)
```cpp
constexpr const int& getX() const { return m_x; }
```

A member function that returned a const pointer to const instead might look something like this:
```cpp
constexpr const int* const getXPtr() const { return &m_x; }
```

> [!NOTE]
> The second `const` (top-level `const` on the returned pointer **value**) is ignored by the compiler; `-Wextra` warns *"type qualifiers ignored on function return type"*. Write `constexpr const int* getXPtr() const { return &m_x; }`.

### Class Templates and Constexpr
- Before C++23, if a `constexpr` member function of a class template cannot be `constexpr` for a particular template argument (e.g. `Wrapper<std::string>::get()` copies a `std::string` in C++17), it is **silently** treated as non-`constexpr` for that type. There is no error until that call is used where a constant expression is required.
- C++23 (P2448) made "`constexpr` that can never be constant-evaluated" legal for all functions.

### `consteval` Constructors (C++20)
- A `consteval` constructor is an immediate function: **every construction must be a constant expression**.
- The **object** does not have to be `constexpr`. It can be an ordinary runtime variable; only the constructor call runs at compile-time. Combined with `throw`, invalid arguments become compile errors:

```cpp
class Percent
{
    int m_value{};
public:
    consteval Percent(int v) : m_value{ v } { if (v < 0 || v > 100) throw std::out_of_range{ "bad" }; }
    constexpr int get() const { return m_value; }
};
Percent tax{ 18 };            // OK, ordinary object
// Percent bad{ 150 };        // compile ERROR
// Percent p{ userInput };    // compile ERROR: argument is not a constant expression
```

> [!TIP]
> `std::format` uses this technique (C++20) to check format strings at compile-time.

### `mutable` Members and Constexpr Objects
- Reading a `mutable` member of a `constexpr` object is **not** a constant expression (*"mutable 'Cache::hits' is not usable in a constant expression"*), because it may change at runtime. Its other members can be read normally.
- A `mutable` member of an object created **inside** the constant evaluation can be read and modified (its whole lifetime is inside the evaluation). g++ 11 wrongly rejects this; GCC 14 accepts it.

### `static constexpr` Data Member of the Class's Own Type
- Inside its own definition the class is **incomplete**, so `static constexpr Point origin{ 0, 0 };` inside `struct Point` is an error (*"has incomplete type"*).
- Fix (C++17): declare it inside the class, define it after the class:

```cpp
struct Point { int x{}, y{}; static const Point origin; };
inline constexpr Point Point::origin{ 0, 0 };
```

- Other `static constexpr` members, and why they are implicitly inline since C++17: [Chapter 15](../15_More_on_Classes/Readme.md).

### Operators, Copies, and Virtual Functions
- Overloaded operators can be `constexpr` ([Chapter 21](../21_Operator_Overloading/Readme.md)). Defaulted comparisons (C++20: `operator==` and `operator<=>` `= default`) are `constexpr` automatically when possible.
- User-defined literals can be `constexpr`: `constexpr Meters operator""_km(long double km) { return Meters{ km * 1000 }; }`.
- Implicit copy/move constructors and assignment operators are `constexpr` when possible: `constexpr` objects can be copied into other `constexpr` objects, and objects created during constant evaluation can be assigned.
- **C++20:** virtual functions can be `constexpr` and virtual dispatch works at compile-time. A `constexpr` function may override a non-`constexpr` one and vice versa.

> [!NOTE]
> g++ 11 bug: when the base destructor is virtual, the derived class's implicit or `= default` destructor is rejected in constant evaluation (*"used before its definition"*). Workaround: `constexpr ~Derived() override {}`. GCC 14 accepts it. Full coverage of `constexpr` and virtual functions: [Chapter 25](../25_Virtual_Functions/Readme.md).

```cpp
struct Vec2
{
    int x{}, y{};
    constexpr Vec2 operator+(const Vec2& o) const { return { x + o.x, y + o.y }; }
    bool operator==(const Vec2&) const = default;   // implicitly constexpr
};
static_assert(Vec2{ 1, 2 } + Vec2{ 3, 4 } == Vec2{ 4, 6 });
```

### 📁 Code Examples
- [`1_constexpr_aggregate.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/1_constexpr_aggregate.cpp) — `constexpr` with aggregate types
- [`2_constexpr_non_aggregate.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/2_constexpr_non_aggregate.cpp) — `constexpr` constructor in non-aggregate class (it is what makes the class a literal type)
- [`3_constexpr_members_needed_by_non_constexpr.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/3_constexpr_members_needed_by_non_constexpr.cpp) — `constexpr` members called from non-constexpr context
- [`4_constexpr_non_const_member_can_modify_data.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/4_constexpr_non_const_member_can_modify_data.cpp) — `constexpr` non-const member functions modifying data members
- [`5_literal_type_rules.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/5_literal_type_rules.cpp) — The three literal-type rules: non-constexpr constructor, `volatile` member, user-written destructor and virtual base all fail; `constexpr` destructor works; an aggregate holding `std::string` is literal with C++20 library support
- [`6_defaulted_ctor_is_constexpr.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/6_defaulted_ctor_is_constexpr.cpp) — `= default` constructors are `constexpr` automatically (correction), when they cannot be, and the C++20 rule for uninitialized members
- [`7_constexpr_member_function_rules.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/7_constexpr_member_function_rules.cpp) — Declaration/definition must agree, chaining via `*this`, `static constexpr` member function, returning references/pointers, and class-template members that are silently non-`constexpr` for `std::string`
- [`8_consteval_constructor.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/8_consteval_constructor.cpp) — A `Percent` type whose `consteval` constructor validates the value at compile-time, used as an ordinary runtime object
- [`9_mutable_and_self_type_static_members.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/9_mutable_and_self_type_static_members.cpp) — `mutable` members of a `constexpr` object are not readable at compile-time; `static constexpr` member of the class's own type via an out-of-class `inline constexpr` definition
- [`10_constexpr_operators_and_virtual.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/14_Introduction_to_classes/14_15_Constexpr_aggregates_n_classes/10_constexpr_operators_and_virtual.cpp) — `constexpr operator+`, defaulted `==`/`<=>`, a `constexpr` user-defined literal, `constexpr` copy/assignment, and compile-time virtual dispatch (C++20)
