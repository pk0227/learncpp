# C++ Declaration Keywords Cheat Sheet (C++98 → C++26)

Every keyword or attribute that can appear in the **declaration** of a variable (member or non-member) or a function (member or non-member), what it changes, where it is allowed, and how the keywords combine.

**How rules were checked:** every "allowed / error" rule in this sheet was compiled on **g++ 11.4** (the system compiler) and **g++ 14**. C++26 rules that GCC 14 does not implement yet are marked **(C++26, not in GCC 14)** and come from the adopted papers.

**Legend:** ✅ allowed · ❌ ill-formed (compile error) · ⚠️ deprecated or removed · `→` "becomes / means"

> This sheet is a living document. When a chapter is read, corrected or extended, review that topic through this sheet too: which keywords apply, how each changes the behavior, and which combinations are invalid. Then update the rules here and the [Where it's covered](#10-where-its-covered-in-this-repo) table. See [Maintenance](#12-maintenance).

---

## Table of Contents
1. [The Properties These Keywords Change](#1-the-properties-these-keywords-change)
2. [Master Matrix: Which Keyword Goes Where](#2-master-matrix-which-keyword-goes-where)
3. [Implied Keywords (What You Get for Free)](#3-implied-keywords-what-you-get-for-free)
4. [Invalid Combinations (With GCC Messages)](#4-invalid-combinations-with-gcc-messages)
5. [Per-Entity Guide](#5-per-entity-guide)
6. [Order of the Parts in a Member Function Declaration](#6-order-of-the-parts-in-a-member-function-declaration)
7. [Attributes](#7-attributes)
8. [Version Timeline](#8-version-timeline)
9. [Interview Quick Answers](#9-interview-quick-answers)
10. [Where It's Covered in This Repo](#10-where-its-covered-in-this-repo)
11. [Not Covered in a Chapter Yet](#11-not-covered-in-a-chapter-yet)
12. [Maintenance](#12-maintenance)

---

## 1. The Properties These Keywords Change

Each keyword changes one (sometimes two) of these properties. Asking "which property does this keyword change?" is the fastest way to reason about any declaration.

| Property | Question it answers | Keywords |
|---|---|---|
| **Storage duration** | How long does the object live? | `static`, `thread_local`, `extern` (refers to an existing one) |
| **Linkage** | Can other translation units (files) see the name? | `static`, `extern`, `inline`, `const`/`constexpr` (namespace scope), `extern "C"`, `export` (modules) |
| **One-definition rule (ODR)** | May the definition appear in several files? | `inline` (and everything that implies it) |
| **Evaluation / initialization time** | Compile time or runtime? | `constexpr`, `consteval`, `constinit` |
| **Mutability** | Can it change? Through what? | `const`, `volatile`, `mutable` |
| **Which objects a member function accepts** | Callable on const objects? on rvalues? | trailing `const`, `volatile`, `&`, `&&`, explicit object parameter `this` (C++23) |
| **Class association** | Per object or per class? Has `this`? | `static` (members) |
| **Dispatch** | Resolved at compile time or through the vtable? | `virtual`, `override`, `final`, `= 0` |
| **Conversions** | Can it be used implicitly? | `explicit`, `explicit(bool)` (C++20) |
| **Access** | Who may touch private members? | `friend` |
| **Exceptions** | Can it throw? | `noexcept`, `noexcept(expr)` |
| **Existence** | Does the function exist / is it generated? | `= default`, `= delete`, `= delete("reason")` (C++26) |
| **Layout** | Alignment and size | `alignas`, `[[no_unique_address]]` |
| **Diagnostics / hints / contracts** | Warnings, optimizer hints, checked conditions | attributes (`[[nodiscard]]`, ...), `pre`/`post` (C++26) |

---

## 2. Master Matrix: Which Keyword Goes Where

Columns: **NS var** = namespace-scope (global) variable · **Local** = block-scope variable · **NSDM** = non-static data member · **SDM** = static data member · **Free fn** = non-member function · **Member fn** = non-static member function · **Static fn** = static member function · **Ctor / Dtor** = constructor / destructor · **Lambda** = lambda expression.

| Keyword | NS var | Local | NSDM | SDM | Free fn | Member fn | Static fn | Ctor | Dtor | Lambda |
|---|---|---|---|---|---|---|---|---|---|---|
| `static` | ✅ internal linkage | ✅ static storage | → makes it an SDM | (defines it) | ✅ internal linkage | → makes it a static fn | (defines it) | ❌ | ❌ | ✅ C++23 (captureless) |
| `extern` | ✅ declare only | ✅ refers to a global | ❌ | ❌ | ✅ (default anyway) | ❌ | ❌ | ❌ | ❌ | ❌ |
| `thread_local` | ✅ | ✅ implies `static` | ❌ | ✅ with `static` | ❌ | ❌ | ❌ | ❌ | ❌ | ❌ |
| `mutable` | ❌ | ❌ | ✅ (not const/ref) | ❌ | ❌ | ❌ | ❌ | ❌ | ❌ | ✅ copies modifiable |
| `inline` | ✅ C++17 | ❌ | ❌ | ✅ C++17 | ✅ | ✅ (implicit if defined in class) | ✅ | ✅ | ✅ | (implicit) |
| `const` (object) | ✅ internal linkage | ✅ | ✅ deletes copy assignment | ✅ | (return type only) | trailing `const` ✅ | trailing ❌ | ❌ | ❌ | (call operator is const by default) |
| `volatile` | ✅ | ✅ | ✅ | ✅ | (⚠️ volatile return/params C++20) | trailing `volatile` ✅ | trailing ❌ | ❌ | ❌ | ❌ |
| `constexpr` | ✅ implies `const` | ✅ | ❌ | ✅ implies `inline` | ✅ implies `inline` | ✅ | ✅ | ✅ | ✅ C++20 | ✅ C++17 (implicit when possible) |
| `consteval` | ❌ | ❌ | ❌ | ❌ | ✅ C++20 | ✅ | ✅ | ✅ | ❌ | ✅ C++20 |
| `constinit` | ✅ C++20 | only `static`/`thread_local` locals | ❌ | ✅ | ❌ | ❌ | ❌ | ❌ | ❌ | ❌ |
| `virtual` | ❌ | ❌ | ❌ | ❌ | ❌ | ✅ (not templates) | ❌ | ❌ | ✅ | ❌ |
| `override` / `final` | ❌ | ❌ | ❌ | ❌ | ❌ | ✅ virtual only | ❌ | ❌ | ✅ | ❌ |
| `= 0` (pure) | ❌ | ❌ | ❌ | ❌ | ❌ | ✅ virtual only | ❌ | ❌ | ✅ (needs a body) | ❌ |
| `explicit` / `explicit(bool)` | ❌ | ❌ | ❌ | ❌ | ❌ | conversion operators only | ❌ | ✅ | ❌ | ❌ |
| `friend` | ❌ | ❌ | ❌ | ❌ | ✅ declared inside a class | ✅ (another class's member) | ✅ (another class's) | ✅ (another class's) | ✅ (another class's) | ❌ |
| `noexcept` | ❌ | ❌ | ❌ | ❌ | ✅ | ✅ | ✅ | ✅ | ✅ (implicit) | ✅ |
| `&` / `&&` (ref-qualifier) | ❌ | ❌ | ❌ | ❌ | ❌ | ✅ | ❌ | ❌ | ❌ | ❌ |
| explicit object param `this` (C++23) | ❌ | ❌ | ❌ | ❌ | ❌ | ✅ (not virtual) | ❌ | ❌ | ❌ | ✅ |
| `= default` | ❌ | ❌ | ❌ | ❌ | ✅ only `friend` comparison operators (C++20) | ✅ special members, comparisons | ❌ | ✅ | ✅ | ❌ |
| `= delete` (`("reason")` C++26) | ❌ | ❌ | ❌ | ❌ | ✅ | ✅ | ✅ | ✅ | ✅ (makes the type hard to use) | ❌ |
| `pre(...)` / `post(...)` (C++26) | ❌ | ❌ | ❌ | ❌ | ✅ | ✅ (not virtual) | ✅ | ✅ | ✅ | ✅ |
| `alignas` | ✅ | ✅ | ✅ (not bit-fields) | ✅ | ❌ (GCC accepts silently) | ❌ | ❌ | ❌ | ❌ | ❌ |
| `extern "C"` | ✅ | ❌ | ❌ | ❌ | ✅ (no overloading) | ❌ | ❌ | ❌ | ❌ | ❌ |
| `export` (C++20 modules) | ✅ | ❌ | ❌ | ❌ | ✅ | (export the class) | (export the class) | | | ❌ |
| `register` | ⚠️ removed C++17 | | | | | | | | | |
| `auto` (as storage class) | ⚠️ removed C++11 (now a type placeholder) | | | | | | | | | |

> **Trailing `const` vs leading `const`:** `const int f();` makes the *return type* const (warned as ignored for scalars). `int f() const;` is a const *member function*. Only the trailing form changes which objects can call it.

---

## 3. Implied Keywords (What You Get for Free)

| You write | You also get | Since |
|---|---|---|
| `constexpr` variable | `const` | C++11 |
| `constexpr` / `consteval` function | `inline` | C++11 / C++20 |
| `static constexpr` data member | `inline` (no out-of-class definition needed) | C++17 |
| Member function **defined** inside the class | `inline` | C++98 |
| `friend` function **defined** inside the class | `inline`, and only found by ADL ("hidden friend") | C++98 |
| `const` (or `constexpr`) variable at namespace scope | **internal** linkage (each file gets its own copy) unless `extern` or `inline` | C++98 / C++17 |
| `thread_local` local variable | `static` storage | C++11 |
| Destructor (any) | `noexcept` (unless a member/base destructor can throw) | C++11 |
| `override` or `final` on a function | it must be `virtual` (and is) | C++11 |
| A function that overrides a virtual function | `virtual` (even without the keyword) | C++98 |
| `= default` / implicit special member | `constexpr` and `noexcept` when possible | C++11/C++20 |
| A `const` or reference **data member** | copy and move **assignment** deleted | C++11 |
| A user-declared copy constructor, copy assignment or destructor | **no implicit move** operations (moves become copies) | C++11 |
| A lambda | `operator()` is `const` (unless `mutable`) and `constexpr` when possible | C++11 / C++17 |

---

## 4. Invalid Combinations (With GCC Messages)

All messages below are from g++ 11 / g++ 14.

| Code | Why it fails | GCC says |
|---|---|---|
| `constinit constexpr int x = 1;` | pick one | *"can use at most one of the 'constinit' and 'constexpr' specifiers"* |
| `int main(){ constinit int x = 1; }` | needs static or thread storage | *"'constinit' can only be applied to a variable with static or thread storage duration"* |
| `constinit int x = f();` (`f` not constexpr) | must be constant-initialized | *"'constinit' variable 'x' does not have a constant initializer"* |
| `consteval int x = 1;` | consteval is for functions | *"a variable cannot be declared 'consteval'"* |
| `struct S { consteval ~S() {} };` | destructors cannot be consteval | *"a destructor cannot be 'consteval'"* |
| `struct S { constexpr int v = 1; };` | only static members may be constexpr | *"non-static data member 'v' declared 'constexpr'"* |
| `struct S { constinit int c = 0; };` | same for constinit | *"non-static data member 'c' declared 'constinit'"* |
| `struct S { mutable const int x = 1; };` | mutable contradicts const | *"'const' 'x' cannot be declared 'mutable'"* |
| `struct S { mutable static int x; };` | mutable is per object | *"'static' specifier conflicts with 'mutable'"* (GCC 14) |
| `struct S { mutable int& r; };` | references cannot change anyway | *"reference 'r' cannot be declared 'mutable'"* |
| `mutable int x = 1;` (namespace scope) | members only | *"non-member 'x' cannot be declared 'mutable'"* |
| `struct S { virtual static void f(); };` | no `this`, no vtable slot | *"cannot be declared both 'virtual' and 'static'"* |
| `struct S { virtual S(); };` | object type unknown before construction | *"constructors cannot be declared 'virtual'"* |
| `template <class T> virtual void f(T);` | vtable size must be fixed | *"templates may not be 'virtual'"* |
| `virtual friend void g();` | a friend is not a member | *"virtual functions cannot be friends"* |
| `virtual void f();` at namespace scope | members only | *"'virtual' outside class declaration"* |
| `struct S { explicit void f(); };` | constructors / conversions only | *"only declarations of constructors and conversion operators can be 'explicit'"* |
| `struct S { static void f() const; };` | no object to be const | *"static member function ... cannot have cv-qualifier"* |
| `struct S { static void f() &; };` | no object to be an lvalue | *"static member function ... cannot have ref-qualifier"* |
| `void f() override;` without a virtual base function | nothing to override | *"marked 'override', but does not override"* |
| `void f() final;` on a non-virtual function | final needs virtual | *"marked 'final', but is not virtual"* |
| `void f() &; void f();` in one class | all-or-none ref-qualifiers per overload set | *"cannot be overloaded with 'void S::f() &'"* |
| `struct S { thread_local int x; };` | per-thread needs static storage | *"storage class specified for 'x'"* |
| `struct S { extern int x; };` | members have class linkage | *"storage class specified for 'x'"* |
| `int main(){ inline int x = 1; }` | inline is for namespace/class scope | *"'inline' specifier invalid for variable 'x' declared at block scope"* |
| `thread_local void f();` | functions have no storage duration | *"storage class 'thread_local' invalid for function 'f'"* |
| `struct S { static int b : 3; };` | bit-fields are per object | *"static member 'b' cannot be a bit-field"* |
| `struct S { static const double d = 1.5; };` | in-class init of `static const` only for integral/enum | *"'constexpr' needed for in-class initialization of static data member"* |
| `static friend void g();` | friends take no storage class | *"storage class specifiers invalid in friend function declarations"* |
| `consteval int f() const override;` overriding a non-consteval virtual | consteval and non-consteval cannot override each other | *"'consteval' function ... overriding non-'consteval' function"* |
| `void f(this S&) const;` / `virtual void f(this S&);` / `static void f(this S&);` (C++23) | the explicit object replaces cv/ref/static/virtual | *"explicit object member function ... cannot have cv-qualifier"*, *"... cannot be 'virtual'"*, *"... cannot be 'static'"* |
| `[](int x) static mutable { ... }` (C++23) | static lambda has no object to mutate | *"'mutable' specifier conflicts with 'static'"* |
| `register int x;` (C++17) | removed | *"ISO C++17 does not allow 'register' storage class specifier"* (only a **warning** on GCC unless `-pedantic-errors`) |
| `auto int x = 1;` | old storage-class meaning removed in C++11 | *"two or more data types in declaration of 'x'"* |

---

## 5. Per-Entity Guide

Use this section when studying one kind of entity: it lists every keyword that applies and what it changes.

### 5.1 Namespace-Scope (Global) Variable
| Keyword | Effect |
|---|---|
| *(none)* | static storage, **external** linkage, zero-initialized then dynamically initialized |
| `static` | **internal** linkage (file-local). Modern alternative: an unnamed namespace |
| `extern` | declaration only (definition is elsewhere). `extern int g = 1;` is a definition (GCC warns *"initialized and declared 'extern'"*) |
| `const` | read-only, **internal** linkage by default (C++ only, not C) |
| `constexpr` | compile-time constant, implies `const` → internal linkage |
| `inline` (C++17) | one shared object across all files; combine as `inline constexpr` for header constants |
| `constinit` (C++20) | constant initialization guaranteed (no static initialization order fiasco), but still **mutable** |
| `thread_local` | one object per thread |
| `volatile` | every access is a real memory access (hardware registers, signal handlers); **not** a thread-safety tool |
| `extern "C"` | C language linkage (no name mangling) |
| `export` (C++20) | visible to importers of the module |
| `alignas(N)` | alignment requirement |
| attributes | `[[maybe_unused]]`, `[[deprecated]]` |

### 5.2 Local (Block-Scope) Variable
| Keyword | Effect |
|---|---|
| *(none)* | automatic storage (created and destroyed with the scope) |
| `static` | static storage: initialized once, on first pass, **thread-safe** since C++11; keeps its value between calls |
| `thread_local` | per-thread, implies `static` |
| `const` / `constexpr` | read-only / compile-time constant. `static constexpr` local: one copy, not rebuilt per call |
| `static constinit` / `thread_local constinit` | compile-time initialized, still mutable (a plain local cannot be `constinit`) |
| `extern` | refers to a namespace-scope variable defined elsewhere |
| `volatile` | as above |
| `alignas(N)` | alignment |
| attributes | `[[maybe_unused]]`, `[[indeterminate]]` (C++26, not in GCC 14: opt out of "erroneous behavior" for uninitialized reads) |
| ❌ | `inline`, `mutable`, `consteval`, `virtual`, `explicit` |
| Inside a `constexpr` function | `static`/`thread_local` locals: ❌ until C++23; C++23 allows the declaration, and `static constexpr` locals are usable at compile time |

### 5.3 Non-Static Data Member
| Keyword | Effect |
|---|---|
| `const` | must be initialized (member initializer list or default initializer); **deletes copy/move assignment** |
| reference member (`T&`) | same consequences as `const` |
| `mutable` | can be modified inside `const` member functions (caches, mutexes, counters); not on const/static/reference members |
| `volatile` | as for variables; a `volatile` member makes the class a non-literal type (no `constexpr` objects) |
| `alignas(N)` | alignment (not on bit-fields) |
| `[[no_unique_address]]` (C++20) | an empty member may take no space |
| `[[maybe_unused]]`, `[[deprecated]]` | diagnostics |
| ❌ | `constexpr`, `constinit`, `inline`, `extern`, `thread_local`, `register`, `auto` as the type (`static` makes it an SDM) |
| Aggregate status | `const` and reference members keep a class an aggregate; `private`/`protected` non-static members do not |

### 5.4 Static Data Member
| Keyword | Effect |
|---|---|
| `static` | one object per class, no `this` needed; defined once outside the class (before C++17) |
| `static const` integral/enum | may be initialized in the class |
| `static constexpr` | any literal type, initialized in the class, implicitly `inline` (C++17) |
| `static inline` (C++17) | defined in the class, no out-of-class definition |
| `static constinit` (C++20) | compile-time initialized, mutable |
| `static thread_local` | one per thread |
| `static constexpr` of the class's own type | must be declared in the class and defined after it (the class is incomplete inside its own body) |
| ❌ | `mutable`, bit-fields, `constexpr` without `static` |

### 5.5 Non-Member (Free) Function
| Keyword | Effect |
|---|---|
| *(none)* | external linkage |
| `static` | internal linkage |
| `inline` | may be defined in several files (headers); it is about the ODR, not about inlining |
| `constexpr` | may run at compile time (implies `inline`) |
| `consteval` (C++20) | must run at compile time (immediate function) |
| `noexcept` / `noexcept(expr)` | non-throwing; part of the function **type** since C++17 (`void(*)() noexcept` does not accept a throwing function) |
| `= delete` | the overload exists but using it is an error (blocks unwanted conversions); `= delete("reason")` is C++26 (not in GCC 14) |
| `friend` (declared inside a class) | may access the class's private members; if defined inside the class it is a hidden friend (ADL only) |
| `extern "C"` | C linkage, cannot be overloaded |
| `export` (C++20) | module export |
| trailing `requires` (C++20, templates) | participates only if the constraint holds |
| `pre(cond)` / `post(r : cond)` (C++26, not in GCC 14) | contract assertions |
| attributes | `[[nodiscard]]`, `[[nodiscard("why")]]` (C++20), `[[noreturn]]`, `[[deprecated]]`, `[[maybe_unused]]` |
| ⚠️ | `volatile` parameters and return types deprecated (C++20) |

### 5.6 Non-Static Member Function
| Keyword | Effect |
|---|---|
| trailing `const` | `this` is `const T*`: callable on const objects; can overload with the non-const version. Part of the signature: a derived `int f()` does **not** override a base `virtual int f() const` (it hides it) |
| trailing `volatile` | callable on volatile objects |
| trailing `&` / `&&` | callable only on lvalues / only on rvalues; overload on value category (`const &&` is legal too) |
| `virtual` | dynamic dispatch through the vtable; can be `constexpr` since C++20 |
| `override` | compile error unless it really overrides |
| `final` | cannot be overridden further (also `class X final`) |
| `= 0` | pure virtual: the class becomes abstract |
| `inline` | implicit when defined in the class |
| `constexpr` / `consteval` | compile-time evaluation; on a constexpr object only `const` member functions can be called |
| `noexcept` | non-throwing; move operations should be `noexcept` so `std::vector` moves instead of copying |
| `explicit` | conversion operators only (`explicit operator bool()`) |
| `= default` / `= delete` | special members and comparisons (`= default`), any function (`= delete`) |
| explicit object parameter (C++23) | `void f(this const S& self)`: deducing this; replaces cv/ref qualifiers; not with `virtual` or `static` |
| `static` on `operator()` / `operator[]` (C++23) | operator without `this` (no object needed) |
| `friend` | declares another class's member function a friend |
| attributes | `[[nodiscard]]`, `[[deprecated]]`, `[[noreturn]]` |
| ❌ | `mutable`, `thread_local`, `extern`, `constinit` |

### 5.7 Static Member Function
| Keyword | Effect |
|---|---|
| `static` | no `this`: cannot touch non-static members; callable as `S::f()` |
| `constexpr` / `consteval` / `noexcept` / `inline` / `= delete` | as for free functions |
| ❌ | `virtual`, trailing `const`/`volatile`, `&`/`&&`, explicit object parameter |

### 5.8 Constructors and Destructors
| Keyword | Constructor | Destructor |
|---|---|---|
| `explicit` / `explicit(bool)` (C++20) | ✅ blocks copy-initialization `S s = 5;` (direct `S s(5)` still works) | ❌ |
| `constexpr` | ✅ makes the class usable as a literal type | ✅ C++20 |
| `consteval` | ✅ objects only created at compile time | ❌ |
| `virtual` | ❌ | ✅ required for deleting a derived object through a base pointer |
| `noexcept` | ✅ (move constructor: important) | implicit |
| `= default` / `= delete` | ✅ | ✅ |
| `= 0` | ❌ | ✅ pure virtual destructor (still needs a definition) |
| `[[nodiscard]]` | ✅ C++20 (warns on discarded temporaries) | ❌ |
| `inline` | implicit when defined in the class | same |

### 5.9 Lambdas
| Specifier | Effect |
|---|---|
| `mutable` | by-copy captures can be modified (call operator not const) |
| `constexpr` (C++17) | explicit; lambdas are constexpr automatically when possible |
| `consteval` (C++20) | compile-time only |
| `static` (C++23) | captureless lambda with a static call operator |
| `noexcept` | non-throwing call operator |
| explicit object parameter (C++23) | `[](this auto&& self, int n) { ... self(n - 1); }` enables recursive lambdas |
| trailing `requires` / template parameters (C++20) | constrained generic lambdas |
| `pre`/`post` (C++26) | contracts |
| attributes on the call operator (C++23, P2173) | `[] [[nodiscard]] () { return 1; }` warns when the result is ignored |

---

## 6. Order of the Parts in a Member Function Declaration

The leading decl-specifiers (`static`, `inline`, `constexpr`, `virtual`, `explicit`, `friend`, type) may appear **in any order** (`int static x;` is legal but poor style). The trailing parts have a **fixed order**:

```cpp
[[attributes]] virtual constexpr ReturnType name(params)
    const volatile          // 1. cv-qualifiers
    &                       // 2. ref-qualifier (& or &&)
    noexcept(expr)          // 3. exception specification
    -> TrailingReturn       // 4. trailing return type (with auto)
    override final          // 5. virt-specifiers
    requires Constraint     // 6. trailing requires-clause (templates)
    pre(...) post(...)      // 7. contracts (C++26)
    = 0 / = default / = delete / { body };
```

Verified: `int f() const & noexcept override final;` and `auto g() const -> int override;` compile; `int f() const override noexcept;` and `void f() noexcept const;` do not.

### 6.1 Out-of-Class Member Function Definitions: Which Keywords Are Repeated?

| Where | Keywords | GCC error if wrong |
|---|---|---|
| In-class declaration **only** | `static`, `virtual`, `override`, `final`, `explicit`, `friend`, default arguments, `= 0` | *"cannot declare member function ... to have static linkage"*, *"'virtual' outside class declaration"*, *"virt-specifiers ... not allowed outside a class definition"*, *"'explicit' outside class declaration"*, *"default argument given for parameter"*, *"initialized like a variable"* |
| **Both** declaration and definition | `const`, `volatile`, `&` / `&&` | *"no declaration matches"* |
| **Both** | `noexcept` | *"different exception specifier"* |
| **Both** (all declarations agree) | `constexpr`, `consteval` | *"redeclaration ... differs in 'constexpr'"* |
| Either | `inline`; attributes (put `[[nodiscard]]` on the declaration callers see) | |
| Definition only | `= default` (then the function is user-provided) | `= delete` must be on the first declaration (g++ 11 accepts it later silently; GCC 14 warns) |

### 6.2 Member Function Overloading Rules

| Can overload on | Cannot overload on |
|---|---|
| parameters; trailing `const`/`volatile`; ref-qualifier (all-or-none per parameter list) | return type alone; `static` vs non-static with the same parameters; `noexcept` alone |

---

## 7. Attributes

| Attribute | Applies to | Effect | Since |
|---|---|---|---|
| `[[noreturn]]` | functions | never returns (throws, aborts, loops) | C++11 |
| `[[carries_dependency]]` | functions, params | memory_order_consume chains | C++11, ⚠️ **removed in C++26** (P3475); GCC ignores it |
| `[[deprecated]]`, `[[deprecated("msg")]]` | almost everything | warning on use | C++14 |
| `[[fallthrough]]` | statement in a switch | intentional fall-through | C++17 |
| `[[nodiscard]]` | functions, types (class/enum) | warning when the result is ignored | C++17 |
| `[[nodiscard("reason")]]`, on constructors | functions, constructors | with message; constructors too | C++20 |
| `[[maybe_unused]]` | variables, members, functions, params, types, (C++26: structured bindings, labels) | silences unused warnings | C++17 |
| `[[likely]]` / `[[unlikely]]` | statements / branches | branch hints | C++20 |
| `[[no_unique_address]]` | non-static data members | empty member may take no space | C++20 |
| `[[assume(expr)]]` | statement | optimizer may assume expr is true (UB if false) | C++23 (GCC 13+) |
| `[[indeterminate]]` | local variables, params | uninitialized value is indeterminate, not erroneous | C++26 (P2795), not in GCC 14 |
| `[[=expr]]` annotations | declarations | values readable by C++26 reflection | C++26 (P3394), not in GCC 14 |

---

## 8. Version Timeline

| Standard | Added / changed |
|---|---|
| **C++98** | `static`, `extern`, `const`, `volatile`, `mutable`, `inline` (functions), `virtual`, `explicit` (constructors), `friend`, `register`, `auto` (storage) |
| **C++11** | `constexpr`, `noexcept`, `thread_local`, `override`, `final`, `= default`, `= delete`, `alignas`, ref-qualifiers, `[[noreturn]]`, `[[carries_dependency]]`, explicit conversion operators; `auto` storage class **removed** (now a type placeholder); static locals initialized thread-safely |
| **C++14** | relaxed `constexpr` functions (loops, multiple statements), `[[deprecated]]` |
| **C++17** | `inline` variables, `static constexpr` members implicitly inline, `constexpr` lambdas, `noexcept` part of the type, `[[nodiscard]]`, `[[maybe_unused]]`, `[[fallthrough]]`; `register` **removed**; dynamic exception specifications removed |
| **C++20** | `consteval`, `constinit`, `explicit(bool)`, `constexpr` virtual functions and destructors, `= default` comparisons, trailing `requires`, modules `export`, `[[no_unique_address]]`, `[[likely]]`/`[[unlikely]]`, `[[nodiscard("msg")]]`; `throw()` removed; many uses of `volatile` deprecated (P1152) |
| **C++23** | explicit object parameter (deducing this), `static operator()` / `static operator[]`, static lambdas, `[[assume]]`, `static constexpr` locals in constexpr functions; bitwise compound assignment on `volatile` (`|=`, `&=`, `^=`) un-deprecated (P2327) |
| **C++26** | `= delete("reason")` (P2573), contracts `pre`/`post`/`contract_assert` (P2900), `[[indeterminate]]` (P2795), reflection annotations `[[=expr]]` (P3394), attributes on structured bindings; `[[carries_dependency]]` removed; more `constexpr` (placement new, exceptions, structured bindings, virtual inheritance, `void*` casts). Trivial-relocation class specifiers (`trivially_relocatable_if_eligible`, `replaceable_if_eligible`) were adopted and then **removed** from C++26 |

---

## 9. Interview Quick Answers

| Question | Answer |
|---|---|
| What are the three meanings of `static`? | Namespace scope: internal linkage. Block scope: static storage (persists, initialized once, thread-safe). Class member: one per class / no `this` |
| `const` vs `constexpr` vs `consteval` vs `constinit`? | `const`: not modifiable. `constexpr` variable: compile-time constant (implies const); function: *may* run at compile time. `consteval`: function *must* run at compile time. `constinit`: initialized at compile time, *not* const |
| Why `inline constexpr` in headers? | A namespace-scope `constexpr` has internal linkage, so every file gets a copy; `inline` makes it one shared object |
| Does `inline` mean "inline the call"? | No. It relaxes the one-definition rule; inlining is the optimizer's decision |
| Can a constructor be virtual? A destructor? | Constructor: no. Destructor: yes, and it must be for polymorphic deletion |
| Can a static member function be const or virtual? | Neither: it has no `this` |
| What does `mutable` allow? Restrictions? | Modifying a member inside const member functions; not on const, static or reference members |
| What does a `const` data member break? | Copy/move assignment are deleted (and moves of the class fall back to copies where assignment is needed) |
| What does `explicit` prevent? | Implicit conversions and copy-initialization (`S s = 5;`); not direct initialization `S s(5)` |
| Why make move constructors `noexcept`? | `std::vector` uses `std::move_if_noexcept`; a throwing move makes it copy during reallocation |
| `override` vs `final`? | `override` checks that it overrides; `final` forbids further overriding (or inheriting, on a class) |
| What is a hidden friend? | A `friend` function defined inside the class; found only by ADL, so it does not pollute overload sets |
| What does `= delete` do that `private` does not? | It works for any function (including non-members), and the deleted overload still takes part in overload resolution, so it can block specific conversions |
| What is deducing this? | C++23 explicit object parameter `this Self&& self`: one function template replaces const/non-const/&/&& overloads and enables CRTP without templates |
| Is `volatile` for threads? | No. Use `std::atomic`. `volatile` is for memory that changes outside the program (hardware, signals) |

---

## 10. Where It's Covered in This Repo

Links point to chapter Readmes; the section is named in words so links survive heading changes. Update this table whenever a chapter section moves or a topic is added.

| Keyword / topic | Covered in |
|---|---|
| struct vs class defaults (member and base access), full aggregate rules, keywords on data members | [Chapter 14](OOPs/14_Introduction_to_classes/Readme.md), Section 1 |
| Keywords on member functions (overview), out-of-class definition rules, overloading rules, C++20 modules and `inline` | [Chapter 14](OOPs/14_Introduction_to_classes/Readme.md), Section 2 |
| `const` in the signature (override trap), `const` with `&`/`&&`, `const noexcept` | [Chapter 14](OOPs/14_Introduction_to_classes/Readme.md), Section 3 |
| `static`, `extern`, `inline` variables, linkage, `inline constexpr` | [Chapter 5](OOPs/5_Constants_and_Strings/Readme.md), Section 2 (linkage and `inline constexpr`) |
| `const` objects, `const` data members, `const` member functions, `volatile` member functions | [Chapter 14](OOPs/14_Introduction_to_classes/Readme.md), Section 3 |
| `mutable` | [Chapter 14](OOPs/14_Introduction_to_classes/Readme.md), Sections 3 and 15 |
| `explicit`, `explicit(bool)` | [Chapter 14](OOPs/14_Introduction_to_classes/Readme.md), Section 14; [Chapter 21](OOPs/21_Operator_Overloading/Readme.md), Section 11 (typecasts) |
| `= default`, `= delete` (special members) | [Chapter 14](OOPs/14_Introduction_to_classes/Readme.md), Sections 9 and 12; [Chapter 21](OOPs/21_Operator_Overloading/Readme.md), Section 12 |
| `= delete` (blocking overloads) | [Chapter 11](OOPs/11_Function_Overloading_and_Function_Templates/Readme.md), Section 11.4 |
| `constexpr` class members, constructors, `static constexpr` members | [Chapter 14](OOPs/14_Introduction_to_classes/Readme.md), Sections 3 and 15; [Chapter 15](OOPs/15_More_on_Classes/Readme.md), Section 6 |
| `constexpr`, `consteval`, `constinit` functions and variables, `thread_local` with `constinit` | [F_Constexpr_functions](OOPs/F_Constexpr_functions/Readme.md), Sections 1–3 |
| `static` data members and `static inline` | [Chapter 15](OOPs/15_More_on_Classes/Readme.md), Section 6 |
| `static` member functions | [Chapter 15](OOPs/15_More_on_Classes/Readme.md), Section 7 |
| `friend` functions and classes | [Chapter 15](OOPs/15_More_on_Classes/Readme.md), Sections 8–9; [Chapter 21](OOPs/21_Operator_Overloading/Readme.md), Section 2 |
| Ref-qualifiers `&` / `&&`, explicit object parameter | [Chapter 15](OOPs/15_More_on_Classes/Readme.md), Section 10 |
| Destructors, `constexpr` destructors | [Chapter 15](OOPs/15_More_on_Classes/Readme.md), Section 4 |
| `virtual`, `override`, `final`, `= 0`, virtual destructors, `constexpr`/`consteval` virtual | [Chapter 25](OOPs/25_Virtual_Functions/Readme.md), Sections 2–4 and 7 |
| `noexcept`, `noexcept(expr)` | [Chapter 27](OOPs/27_Exceptions/Readme.md), Sections 9–10; [Chapter 22](OOPs/22_Move_Semantics_n_Smart_Pointers/Readme.md), Section 3 |
| `[[no_unique_address]]` | [Chapter 24](OOPs/24_Inheritance/Readme.md), Section 9 |
| `alignas` | [Chapter 5](OOPs/5_Constants_and_Strings/Readme.md); [Chapter 19](OOPs/19_Dynamic_Allocation_%28_Under_Construction_%29_/Readme.md) |
| `static` locals and `static constexpr` locals | [Chapter 5](OOPs/5_Constants_and_Strings/Readme.md), Section 2; [Chapter 20](OOPs/20_Functions/Readme.md), Section 3 |
| Lambdas: `mutable`, `constexpr`, `consteval` | [F_Constexpr_functions](OOPs/F_Constexpr_functions/Readme.md), Section 6; [Interview notes: Lambdas](Interview_Ready_Notes/29_Lambdas.txt) |

---

## 11. Not Covered in a Chapter Yet

Topics this sheet explains that no chapter covers in depth yet. When one gets a chapter section, move it to the table above.

| Topic | Note |
|---|---|
| `thread_local` on its own (per-thread globals, statics) | only mentioned with `constinit` in F_Constexpr_functions |
| `extern "C"` and language linkage | not covered |
| `volatile` deprecations (C++20) and why `volatile` is not for threads | partly in Chapter 14 (member functions) |
| Attributes: `[[nodiscard]]`, `[[noreturn]]`, `[[deprecated]]`, `[[maybe_unused]]`, `[[likely]]`, `[[assume]]` | only scattered mentions |
| `export` (C++20 modules) | not covered |
| `static operator()` / `static operator[]` / static lambdas (C++23) | not covered |
| C++26: `= delete("reason")`, contracts `pre`/`post`, `[[indeterminate]]`, annotations | not covered (not in GCC 14) |

---

## 12. Maintenance

- **When a chapter is discussed or edited:** check its topic against Sections 2–5 of this sheet (allowed keywords, implied keywords, invalid combinations, per-entity behavior), fix anything wrong here, and update Sections 10–11.
- **When a rule is added:** verify it on g++ 11 and g++ 14 if possible; mark C++26-only rules that GCC 14 cannot check.
- **Links:** relative paths from this file (`OOPs/<chapter>/Readme.md`), with `%28`/`%29` for parentheses in folder names. Name sections in words instead of deep `#anchors`.
- **Changelog:** add one line per change below.

### Changelog
| Date | Change |
|---|---|
| Initial | Created: properties, master matrix, implied keywords, invalid combinations, per-entity guide, member-function order, attributes, timeline to C++26, interview answers, coverage tables |
| Ch 14 §1–3 review | Added 6.1 out-of-class definition rules and 6.2 overloading rules; data-member `register`/`auto`, `volatile` → non-literal, aggregate status; `const`-in-signature override trap; Section 10 rows for Chapter 14 Sections 1–3 |
