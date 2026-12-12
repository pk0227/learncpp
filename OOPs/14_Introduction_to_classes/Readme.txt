OOP brings a number of other useful concepts to the table: 
    -- encapsulation, 
    -- abstraction,
    -- inheritance,
    -- polymorphism.

1. Introduction to classes
    -- structs are aggregates. As useful as structs are, structs have a number of deficiencies.

    What is an aggregate?
        -- An aggregate is a class/struct that is simple enough that C++ allows its members to be initialized
           directly using {} without requiring a user-defined constructor.
        -- The key idea: an aggregate exposes its data members for direct initialization.
           Example:
               struct Point { int x; int y; };
               Point p{10, 20};   // p.x == 10, p.y == 20  -- aggregate initialization

    Why does C++ have aggregates?
        -- C++ retained C-style struct direct initialization so that simple data-holder types can be
           initialized naturally with braces without the overhead of writing a constructor.
        -- Aggregates are particularly useful for data-oriented types whose main purpose is to hold data.

    Important correction: struct does NOT mean aggregate.
        -- struct and class are not fundamentally different kinds of types in C++. Both are class types.
        -- The only language-level differences are two defaults:
               member access:     struct -> public,                        class -> private
               base-class access: struct D : B -> public inheritance,      class D : B -> private inheritance
        -- A type is an aggregate only if it satisfies the language's aggregate requirements (full list below).
        -- You can even have an aggregate declared with the class keyword if it satisfies those requirements:
               class Point { public: int x; int y; };
               Point p{10, 20};   // still aggregate initialization (all members public, no ctors)
        -- Conversely, a struct with private (or protected) data members is NOT an aggregate:
               struct SecretPoint
               {
                   int x;           // public by default
               private:
                   int y;           // private member!
               };
               SecretPoint sp{10, 20}; // COMPILE ERROR: cannot aggregate-initialize SecretPoint (has private members)
        -- In C++, aggregate status depends strictly on member access and characteristics ([dcl.init.aggr]), NOT on the struct or class keyword.

    Full aggregate requirements ([dcl.init.aggr], C++20)
        -- An array, or a class with:
               -- no user-declared or inherited constructors. C++20 counts "= default" and "= delete" too
                  (C++11-17 only rejected user-PROVIDED or explicit constructors, so "S() = default;" was still an aggregate)
               -- no private or protected NON-STATIC data members (private static members and member functions are fine)
               -- no virtual functions
               -- no virtual, private or protected base classes (public bases allowed since C++17)
        -- Allowed in an aggregate: member functions (including const ones), static members, a destructor, assignment
           operators, const members, reference members, default member initializers (C++14), public bases (C++17).
        -- (Example: 14_1_Introduction_to_classes/5_aggregate_rules_and_data_member_keywords.cpp)

    Aggregate initialization vs. constructor (list) initialization
        -- The syntax can look identical, but the mechanism is completely different.
        -- Aggregate:     struct Point { int x; int y; };  Point p{10, 20}; -> members initialized directly
        -- Constructor:   struct Point { int x; int y; Point(int x, int y): x(x), y(y){} }; Point p{10, 20};
                          -> {10, 20} invokes Point(int, int) -- this is NO LONGER aggregate initialization.
        -- Once a user-declared constructor is added, brace-init calls the constructor, not aggregate init.

    Partial brace initialization (important behavior)
        -- If fewer initializers are provided than there are members, the remaining members are
           value-initialized (zero-initialized for scalars, default-constructed for class types).
           Example:
               struct Point { int x; int y; };
               Point p{5};     // p.x == 5, p.y == 0  (y is value-initialized to 0)
               Point q{};      // q.x == 0, q.y == 0  (both value-initialized)
        -- This is different from leaving members uninitialized (which produces indeterminate values).

    C++14: default member initializers are allowed in aggregates
        -- Before C++14, a class with brace-or-equal default member initializers was NOT an aggregate.
        -- Since C++14, default member initializers are permitted in aggregates.
           Example (C++14+):
               struct Config { int width = 800; int height = 600; };
               Config c{};         // width=800, height=600  (uses defaults)
               Config c2{1920};    // width=1920, height=600  (second member uses default)
               Config c3{1920, 1080}; // width=1920, height=1080
        -- If an explicit initializer is provided for a member, it overrides the default member initializer.

    C++20: designated initializers work with aggregates
        -- C++20 introduced designated initializers, allowing members to be initialized by name.
           Example:
               struct Point { int x; int y; };
               Point p{.x = 10, .y = 20};   // C++20 designated initializer -- clearer than {10, 20}
               Point q{.y = 5};              // x is value-initialized to 0
        -- Designated initializers only work on aggregates (not on types with constructors).
        -- Order must match declaration order in C++20 (unlike C99 which allowed out-of-order).

    Declaration keywords on data members (see Declaration_Keywords_Cheat_Sheet.md, Sections 5.3 and 5.4)
        -- Allowed on a non-static data member:
               const, reference (T&)   per-object constants; they delete copy/move assignment          -> Section 3
               mutable                 modifiable even in const objects                                -> Section 3
               volatile                every access is a real memory access; the class is no longer a literal type
               alignas(N)              alignment of the member (and so of the class)
               [[no_unique_address]]   an empty member may take no space (C++20)                       -> Chapter 24
               [[deprecated]], [[maybe_unused]]   diagnostics (g++ 11 ignores [[maybe_unused]] on members)
               bit-field ": N"         N bits; a default member initializer is allowed since C++20
        -- "static" makes it a static data member, which can then also be inline, constexpr, constinit, thread_local
           or use auto as its type                                                                     -> Chapter 15
        -- NOT allowed on a non-static data member: constexpr, constinit, inline, extern, thread_local, register, auto.
        -- Aggregate status: const and reference members keep a class an aggregate; private/protected non-static members
           do not; static members never matter.
        -- (Example: 14_1_Introduction_to_classes/5_aggregate_rules_and_data_member_keywords.cpp)

    The class invariant problem for class types which include structs, classes, and unions.
        -- Perhaps the biggest difficulty with structs is that they do not provide an effective way to
           document and enforce class invariants.
        -- A class invariant is a condition that must be true throughout the lifetime of an object in order
           for the object to remain in a valid state. An object that has a violated class invariant is said
           to be in an invalid state, and unexpected or undefined behavior may result from further use of
           that object.

2. Member functions
    -- Functions that belong to a class type are called member functions.
    -- Functions that are not member functions are called non-member functions (or occasionally free functions).
    -- As a reminder, a definition is also a declaration, so if we define a member function inside the class, that counts as a declaration.
    -- Member functions defined inside the class type definition are implicitly inline, so they will not cause violations of the one-definition rule if the class type definition is included into multiple code files.
    -- All (non-static) member functions must be called using an object of that class type.
    -- The object that a member function is called on is implicitly passed to the member function. For this reason, the object that a member function is called on is often called the implicit object.
    -- With non-member functions, we have to explicitly pass an object to the function to work with, and members are explicitly accessed through that object.
    -- Member variables and functions can be defined in any order.

    Why "any order" works: the complete-class context
        -- Normally in C++, a name must be declared before it is used. Inside a class, there is an important
           exception: the body of a member function is analyzed as if the ENTIRE class were already complete.
        -- This means that inside a member function body you may freely use data members and call other member
           functions that are declared TEXTUALLY BELOW the function. The compiler has already seen the whole
           class definition before it compiles any member function body, so forward declarations are not needed.
           Example:
               struct Widget
               {
                   int getDouble() { return value * 2; } // OK: 'value' is declared later, below
                   int value{ 5 };                        // declared after the function that uses it
               };
        -- The same applies to calling a member function declared later:
               struct Widget
               {
                   int a() { return b(); } // OK: b() is declared below a()
                   int b() { return 42; }
               };
        -- This "complete-class context" applies to member function BODIES and default arguments only.

    IMPORTANT: the complete-class context does NOT apply to initialization order.
        -- Being able to NAME a member that is declared later (allowed inside a function body) is a completely
           separate thing from the ORDER in which members are actually initialized (fixed, and covered below).
        -- A member function body runs long after the object has been fully constructed, so by the time the
           body executes, every member already exists -- order is irrelevant there.
        -- Default member initializers and the constructor's member initializer list run DURING construction,
           where declaration order is strictly enforced (see the Warning).

    Warning
    -- Data members are initialized in order of declaration. If the initialization of a data member accesses another data member that isn’t declared until later (and thus hasn’t been initialized yet), the initialization will result in undefined behavior.
    -- For this reason, it’s generally a good idea to avoid using other members inside default member initializers.
    -- Contrast the two rules:
           Inside a member function BODY      -> order-independent (complete-class context). Using a member
                                                 declared later is fine; it is already fully constructed.
           Inside a default member initializer -> order-DEPENDENT. Using a member declared later reads it
           or a member initializer list           before it is initialized -> undefined behavior.

    -- Member functions can be overloaded.
    -- Member functions can be used with both structs and classes.
    -- However, structs should avoid defining constructor member functions, as doing so makes them a non-aggregate.
    -- A class type with a constructor is no longer an aggregate, and we want our structs to remain aggregates.

    -- If your class type has no data members, prefer using a namespace.

    Declaration keywords on member functions (overview; see Declaration_Keywords_Cheat_Sheet.md, Sections 5.6 and 5.7)
        -- A member function can carry these keywords. This chapter and later ones cover each in depth:
               inline                        implicit for in-class definitions (ODR)                      -> this section
               const, volatile (trailing)    type of this; callable on const / volatile objects            -> Section 3
               & / && (trailing)             callable on lvalues / rvalues only                            -> Chapter 15
               static                        no this; called as Class::f()                                 -> Chapter 15
               constexpr / consteval         may / must run at compile time                                -> Section 15, F
               noexcept                      promises not to throw                                         -> Chapter 27
               virtual / override / final / = 0   dynamic dispatch                                         -> Chapter 25
               explicit                      conversion operators only                                     -> Chapter 21
               = default / = delete          generated / forbidden                                         -> Sections 9, 12
               friend                        grants access to a non-member or another class's member       -> Chapter 15
               [[nodiscard]], [[deprecated]] warnings for an ignored result / any use
               explicit object parameter     int f(this const S& self): deducing this (C++23)              -> Chapter 15
               static operator() / operator[]   operators without an object (C++23)
        -- NOT allowed on member functions: mutable, thread_local, extern, constinit, register.
        -- (Example: 14_2_Member functions/7_member_function_keywords_overview.cpp)

    Member functions defined outside the class: which keywords are repeated?
        -- In-class declaration ONLY (repeating them on the definition is an error):
               static, virtual, override, final, explicit, friend, default arguments, = 0
        -- On BOTH the declaration and the definition (part of the type/signature, or must match):
               const, volatile, & / &&      ("no declaration matches" if missing)
               noexcept                     ("different exception specifier")
               constexpr / consteval        ("redeclaration differs in 'constexpr'": all declarations must agree)
        -- Either place: inline (write it on the definition when the definition sits in a header), and attributes such
           as [[nodiscard]] (put them on the in-class declaration, which is what callers see).
        -- "= default" may be written on an out-of-class definition. "= delete" must be on the FIRST declaration
           (g++ 11 silently accepts a later "= delete"; GCC 14 warns).
        -- A pure virtual function may still be defined outside the class (without "= 0").
        -- (Example: 14_2_Member functions/8_out_of_class_definition_keyword_rules.cpp)

    What member functions can and cannot be overloaded on
        -- CAN: parameters, the trailing const / volatile, and the ref-qualifier (&, &&, const &). If one overload with
           the same parameters has a ref-qualifier, all of them must.
        -- CANNOT: return type alone, static vs non-static with the same parameters, noexcept alone.
        -- A temporary (rvalue) can call a non-const member function that has no ref-qualifier.
        -- (Example: 14_2_Member functions/9_member_function_overloading_rules.cpp)

    C++20 modules note
        -- Inside a named module, a member function defined in the class is NOT implicitly inline (P1779). The
           "implicitly inline" rule above applies to ordinary headers and to the global module.
    
3. Const class objects, const member variables and const member functions
    -- Const objects must be initialized at the time of creation.
    -- Modifying the data members of const objects is disallowed.
        -- changing member variables directly (if they are public).
        -- calling member functions that set the value of member variables.
    -- Const objects may not call non-const member functions.
    -- A const object can only call const member functions (and static functions).

    Const objects and default initialization
        -- "Must be initialized" has a precise meaning for class types. A const object written with no
           initializer at all (const T obj;) uses default-initialization, and it compiles only if T is
           const-default-constructible:
               1. T has a USER-PROVIDED default constructor, OR
               2. every data member of T has a default member initializer.
        -- Why: otherwise the members would hold indeterminate values, and because the object is const,
           those garbage values could never be fixed.
        -- A defaulted constructor (T() = default; on its first declaration) is NOT user-provided, so it
           does not satisfy rule 1.
        -- Adding {} (value-initialization) always works, because it zero-initializes the members.
           Example:
               struct NoInitializers { int x; int y; };
               struct WithInitializers { int x{}; int y{ 5 }; };

               const WithInitializers a;    // OK: every member has a default member initializer
               // const NoInitializers b;   // ERROR: uninitialized 'const b'
               const NoInitializers c{};    // OK: value-initialization zeroes x and y

    When does an object become const? (construction and destruction)
        -- const does not apply while the constructor runs. The constructor of a const object can (and must)
           write to the members. Constness begins only when the constructor of the most derived object finishes.
        -- const stops applying when the destructor starts. The destructor of a const object can modify members
           (release resources, reset handles).
        -- That is why constructors and destructors are always called with a non-const this, and why neither
           can be declared const.

    Const member variables (const non-static data members)
        -- A const member variable is a PER-OBJECT constant: each object can hold a different value, fixed once
           at construction and never changed for the lifetime of that object.
               class Account
               {
                   const int m_id;                         // must be set by every constructor
                   const std::string m_currency{ "USD" };  // default member initializer
                   double m_balance{};                     // ordinary, changeable member
               public:
                   Account(int id) : m_id{ id } {}
                   Account(int id, std::string_view cur) : m_id{ id }, m_currency{ cur } {}
               };
        -- Compare with a const OBJECT: a const object makes every member const from the outside, for that one
           object. A const member is const in EVERY object of the class, const or not.
        -- (For a value that is the same for every object, use a static const / static constexpr member instead.
           Static members are covered in Chapter 15.)

        How const member variables must be initialized
            -- A const member must be INITIALIZED, by one of:
                   -- a default member initializer:     const std::string m_currency{ "USD" };
                   -- the member initializer list:      Account(int id) : m_id{ id } {}
            -- If both exist, the member initializer list wins over the default member initializer.
            -- Assigning it in the constructor body is an error:
                   Account(int id) { m_id = id; }   // ERROR: assignment of read-only member
               Why: by the time the constructor body runs, every member is already initialized (Section 8), so
               "=" in the body is ASSIGNMENT, not initialization, and a const member cannot be assigned.
               (A const int left out of the member initializer list is also an error: "uninitialized const member".)
            -- This is one of the cases where the member initializer list is mandatory, not just preferred.
               (The others: reference members, and members or bases with no default constructor.)

        A const member variable is const even in a non-const object
            -- Non-const member functions cannot modify it either:
                   void deposit(double amount) { m_balance += amount;  /* m_id = 0;  ERROR */ }
            -- A const member cannot be mutable (mutable const contradicts itself, see below).
            -- Casting const away and writing to a const member is undefined behavior, EVEN IN A NON-CONST OBJECT:
                   const_cast<int&>(obj.m_id) = 99;   // UB: the member itself was created const
               (Contrast with const_cast on this: there, the object may have been created non-const.
                A const member is always created const.)

        Only static members may be constexpr
            -- constexpr int limit{ 10 };          // ERROR: non-static data member cannot be constexpr
               static constexpr int limit{ 10 };   // OK: class-wide compile-time constant
            -- Why: a non-static member lives inside each object, which may be created at runtime, so its value
               cannot be a compile-time constant of the class.

        Const member variables and the implicit default constructor
            -- If a const member has NO default member initializer (and is not of a class type with a
               user-provided default constructor), the implicit default constructor is DELETED, because it would
               leave the const member uninitialized forever. "= default" is deleted for the same reason.
                   class NoInit { const int m_value; public: int get() const { return m_value; } };
                   // NoInit n;     // ERROR: use of deleted function 'NoInit::NoInit()'
            -- Fix: give the const member a default member initializer, or write a constructor that initializes it.
            -- Aggregates may have const members. Aggregate initialization works, and {} value-initializes the const
               member to 0. Plain default-initialization does not:
                   struct Point { const int x; const int y; };
                   Point p{ 1, 2 };     // OK
                   Point origin{};      // OK: x and y are 0
                   // Point q;          // ERROR: use of deleted function 'Point::Point()'
                   // p.x = 5;          // ERROR: assignment of read-only member

        The hidden costs: assignment is deleted and moves become copies
            -- Copy CONSTRUCTION still works: it initializes the const member of a NEW object, which is allowed.
            -- Copy ASSIGNMENT and move ASSIGNMENT are implicitly DELETED: the const member cannot be assigned.
               Consequences:
                   b = a;                       // ERROR: copy assignment is deleted
                   b = Employee{ "Bob", 50 };   // ERROR: move assignment is deleted
                   std::swap(a, b);             // ERROR: swap needs move assignment
                   staff.erase(staff.begin());  // ERROR: vector::erase shifts elements by assignment
                   std::sort(...);              // ERROR: sort moves elements by assignment
               push_back / emplace_back still work: they CONSTRUCT elements, they do not assign them.
               (Chapter 21 shows how to write operator= by hand to assign only the non-const members.)
            -- Move CONSTRUCTION silently COPIES a const member: std::move on a const member produces const T&&,
               which cannot bind to T&& (the move constructor's parameter), so the copy constructor is chosen.
               For a const std::string member that is a full string copy where a cheap move was expected.
               After  Employee moved{ std::move(source) };  source.name still holds the whole string.
               (Move semantics are covered in Chapter 22.)

        Best practice: prefer private non-const members with getters
            -- C++ Core Guidelines C.12: "Don't make data members const or references in a copyable or movable type."
            -- To make a value unchangeable for callers, make the member PRIVATE and NON-const and provide only a
               getter (no setter). Callers still cannot change it, but the class stays assignable, swappable,
               sortable, and cheaply movable.
                   class Employee
                   {
                       std::string m_name{};      // private, non-const: immutable to callers
                   public:
                       const std::string& name() const { return m_name; }   // getter only, no setName()
                   };
            -- For a value that is the same for every object, use  static constexpr  (class-wide constant).
            -- Const members are reasonable when the type is non-copyable and non-movable anyway, or is never
               reassigned (e.g. an immutable configuration object always handled through a pointer or reference).

        Const pointer member vs pointer-to-const member
            -- Two different "const"s, with very different effects on the class:
                   int* const p   -> the MEMBER is const: p cannot be re-pointed, *p can still change.
                                     Makes the class non-assignable, like any const member.
                   const int* p   -> the POINTEE is const: *p cannot change through p, p can be re-pointed.
                                     The member itself is not const, so the class stays assignable.
            -- Reference members behave like const members: they must be initialized in the member initializer
               list, can never be reseated, and also make copy/move assignment deleted.
               (And, like pointers, they do not make the referent const: see shallow constness below.)

    Const member functions
        -- A const member function is a member function that guarantees it will not modify the object or call any non-const member functions (as they may modify the object).
        -- For member functions defined outside of the class definition, the const keyword must be used on both the function declaration in the class definition, and on the function definition outside the class definition.
        -- Constructors may not be made const, as they need to initialize the members of the object, which requires modifying them. 
        -- Const member functions can 
            -- modify non-members (such as local variables and function parameters).
            -- call non-member functions per usual.
            -- call const member functions.
            The const only applies to members.
        -- Const member functions may be called on non-const objects.
        -- A member function that does not (and will not ever) modify the state of the object should be made const, so that it can be called on both const and non-const objects.
        -- Const objects via pass by const reference.
        -- Member function const and non-const overloading.

    const is part of the signature: overriding and ref-qualifiers
        -- For virtual functions the trailing const must match exactly:
               Base:    virtual int area() const;
               Derived: int area();            -> does NOT override; it hides Base::area. A call through Base& still
                                                  runs Base::area (silent bug; GCC 14 warns with -Wall "was hidden").
               Derived: int area() override;   -> compile error "marked 'override', but does not override".
           Always write override.                                                                      -> Chapter 25
        -- const combined with ref-qualifiers, and which objects can call each form:
               f() const        any object: const or non-const, lvalue or rvalue
               f() const &      also any object (const & binds rvalues), unless an && overload exists
               f() &            non-const lvalues only
               f() &&           rvalues only (temporaries, std::move(x))
               f() const &&     const rvalues (rare; e.g. "= delete" it to forbid calls on const temporaries)
           Typical pair: const T& get() const &  and  T get() &&  (move out of a temporary).          -> Chapter 15
        -- const and noexcept are independent (int size() const noexcept is common). const and static never combine.
           const and constexpr are independent since C++14 (below).
        -- (Example: 14_3_Const_class_objects_n_const_member_functions/25_const_in_signature_override_and_ref_qualifiers.cpp)

    Static member functions cannot be const
        -- The trailing const of a member function qualifies the implicit object (*this).
        -- A static member function has no this pointer, so there is nothing to make const.
           static int count() const;   // ERROR: static member function cannot have cv-qualifier
        -- For the same reason, static member functions cannot be volatile or ref-qualified (& / &&).
        -- A const object may still call a static member function: the function cannot touch any object's
           non-static members, so the call is always safe.

    Overload resolution: calling the const overload from a non-const object
        -- A non-const object always picks the non-const overload (it is an exact match, no const has to be added).
        -- A const object can only pick the const overload.
        -- To call the const overload on a non-const object, view the object through a const reference:
               std::as_const(obj).view();               // C++17, <utility>. Preferred: the intent is obvious.
               static_cast<const T&>(obj).view();       // any standard
        -- std::as_const is deleted for rvalues (as_const(const T&&) = delete), so it cannot hand out a
           dangling reference to a temporary.

    Avoiding duplicated logic in const and non-const overloads
        -- A const/non-const overload pair often contains the same logic (bounds checks, logging, lookups).
           Writing it twice means fixing every bug twice.
        -- Idiom (Scott Meyers, Effective C++ Item 3): write the logic ONCE in the const version, and make the
           non-const version call it and cast the const away from the result:
               const int& at(std::size_t i) const { /* checks */ return m_data[i]; }
               int& at(std::size_t i) { return const_cast<int&>(std::as_const(*this).at(i)); }
        -- Why this is safe: the non-const version can only be called on a non-const object, so the object we
           cast const away from was never really const.
        -- Never do the reverse (the const version calling the non-const one): that would let a const object run
           code that is allowed to modify it.
        -- C++23 alternative: "deducing this" (explicit object parameter) replaces the pair with ONE function.
           self is deduced as T& or const T&, so the return type follows automatically:
               auto& at(this auto& self, std::size_t i) { /* checks */ return self.m_data[i]; }
           (Requires GCC 14+, Clang 18+, MSVC 19.32+. Explicit object parameters are introduced in Chapter 15.)

    Casting const away from this: legal vs undefined behavior
        -- Inside a const member function, this has type const T*.
        -- const_cast<T*>(this) always compiles. Whether MODIFYING the object through it is legal depends on
           how the object was created, not on the function:
               -- object created NON-const, called through a const function or const reference -> legal
               -- object created const                                                -> undefined behavior
        -- Why UB: the compiler may place a const object in read-only memory, or assume its value never
           changes and optimize based on that.
        -- A const member function cannot tell which case it is in, so modifying through const_cast<T*>(this)
           is a bug waiting to happen. Use mutable for hidden state instead.
        -- The only routine safe use is the duplication idiom above, where the object is known to be non-const.

    Shallow constness: pointer and reference members
        -- const is SHALLOW. It protects the members themselves, not what they point or refer to.
        -- Inside a const member function:
               int* m_ptr                becomes int* const      -> the pointer is locked, the pointee is still writable
               int& m_ref                the referent is still writable (a reference can never be reseated anyway)
               std::unique_ptr<int> m_up becomes a const unique_ptr -> operator* still returns int&
               std::vector<int> m_vec    IS deep-const: vector's const operator[] returns const int&
        -- So a const member function can silently change data the object "owns" through a pointer:
               void sneaky() const
               {
                   *m_ptr = 100;      // compiles: the pointee is not const
                   // m_ptr = nullptr; // ERROR: the pointer itself is const
               }
        -- Fixes:
               1. Expose the pointed-to data only through a const/non-const accessor pair returning const T& / T&.
               2. std::experimental::propagate_const<std::unique_ptr<T>> (Library Fundamentals TS v2) makes the
                  pointee const inside const member functions. It ships with libstdc++ and libc++ in
                  <experimental/propagate_const>, but is not part of the C++ standard yet.
        -- Interview angle: "Can a const member function modify data?" Yes: mutable members, and anything
           reached through pointer or reference members.

    Returning by const value is an anti-pattern
        -- const std::string getName() const;   // BAD: the returned temporary is const
           std::string getName() const;         // GOOD
        -- A const temporary cannot bind to T&& (the parameter of the move constructor and move assignment),
           so the caller's  x = obj.getName();  falls back to a COPY.
        -- The trailing const (on the function) is fine. Only const on the RETURN TYPE hurts.
        -- Historical note: pre-C++11 advice was to return const values from operators such as operator+ so that
           (a + b) = c;  would not compile. In C++11 and later, ref-qualify the assignment operator instead:
               T& operator=(const T&) &;     // assignment only allowed on lvalues
           (Ref-qualifiers are covered in Chapter 15. Move semantics are covered in Chapter 22.)

    constexpr member functions are not implicitly const (since C++14)
        -- C++11: a constexpr non-static member function was implicitly const.
        -- C++14: that rule was removed, so constexpr functions can modify members during compile-time
           evaluation. constexpr and const are now independent.
               constexpr int getX() const { return m_x; }   // callable on const (and constexpr) objects
               constexpr int getXNoConst() { return m_x; }  // C++14+: NOT const
        -- Consequence: code that relied on the C++11 rule stops compiling on const objects in C++14 and later,
           unless const is written explicitly.
        -- constexpr objects are implicitly const, so they can only call the const ones.
           (Constexpr classes are covered in Section 15 of this chapter.)

    volatile and const volatile member functions
        -- The trailing qualifier of a member function sets the type of this:
               void f();                 -> this is T*
               void f() const;           -> this is const T*
               void f() volatile;        -> this is volatile T*
               void f() const volatile;  -> this is const volatile T*
        -- All four can be overloaded. A volatile object can only call volatile (or const volatile) member
           functions, exactly as a const object can only call const ones.
        -- Use case: classes modeling memory-mapped hardware registers. Rare in application code.
        -- volatile is NOT a thread-synchronization tool. Use std::atomic or a mutex for threads.

    Mutable data members
        -- In C++, the mutable keyword can be applied to a non-static, non-const class data member.
        -- A mutable data member can be modified even when the object itself is const, and can be modified inside const member functions.
        -- In simple words: const normally locks every data member of the object. mutable exempts ONE member
           from that lock. Everything else stays locked.
           Example:
               struct Date
               {
                   int year{};
                   int month{};
                   mutable int day{};                 // exempt from the const lock

                   void incrementDay() const { day++; }   // OK: day is mutable
               };

               const Date today{2025, 11, 18};
               today.day += 1;         // OK: direct modification of a mutable member on a const object
               today.incrementDay();   // OK: a const member function may modify a mutable member
               // today.year = 2026;   // ERROR: year is not mutable
               // today.month += 1;    // ERROR: month is not mutable

        -- Where to use it: for hidden bookkeeping that is not part of what the object represents.
           Typical uses are:
               -- a counter of how many times a getter was called
               -- a cache holding a result that was already calculated
               -- a std::mutex that must be locked inside const member functions
           Changing this data does not change what the object means to the caller, so the object still
           "looks unchanged" from outside even though it was const.

        -- Two meanings of "const":
               Bitwise constness : not a single bit of the object's memory changes. This is what the compiler checks.
               Logical constness : the object looks and behaves the same to the caller. This is what the programmer cares about.
           mutable lets a class stay logically const even when some hidden bits (counter, cache) change.

        -- Caution: the Date example above compiles, but it is a poor use of mutable. The day is part of what a Date
           means, so changing it on a const Date breaks the promise that const makes. Use mutable only for hidden
           bookkeeping (counters, caches, mutexes), never for the real data of the object.

        -- Where mutable is NOT allowed:
               -- static members: a static member does not belong to any object, so object constness never applies.
               -- const members: "mutable const" contradicts itself.
               -- reference members: a reference can never be reseated, so there is nothing to exempt.
                  (The referent is already modifiable through a reference member, see shallow constness.)
               -- member functions: mutable applies only to data members.
           A mutable member of class type may have its non-const member functions called inside const functions
           (e.g. note.append("x") on a mutable std::string).

        -- Caching (lazy evaluation) with mutable:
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
           Whether the cache is filled or empty, the caller sees the same value, so area() stays logically const.
           Every function that changes the real data must invalidate the cache.

    const, mutable, and thread safety
        -- The C++ standard library guarantees that calling const member functions on the same object from several
           threads at once is race-free. It assumes const functions only READ. Your own types are expected to keep
           the same promise; this is often summarized as "const means thread-safe".
        -- A mutable member breaks that assumption: two threads in the same const function can both WRITE it,
           which is a data race and therefore undefined behavior. The cache above is NOT thread-safe.
        -- Fix ("M&M rule": mutable and mutex go together):
               -- protect the mutable state with a  mutable std::mutex.  lock() is a non-const function, so the
                  mutex itself must be mutable to be locked inside a const member function.
               -- for a single counter or flag, a  mutable std::atomic<T>  is enough.
               mutable std::mutex m_mutex{};
               double area() const
               {
                   std::lock_guard<std::mutex> lock{ m_mutex };   // OK: m_mutex is mutable
                   if (!m_cachedArea) m_cachedArea = m_width * m_height;
                   return *m_cachedArea;
               }
        -- Side effect: std::mutex is neither copyable nor movable, so a class with a mutex member loses its
           implicit copy and move operations. They must be written by hand if needed.

    constexpr in the class context (summary and where to find the details)
        -- Every const-like qualifier a class can use:
               const int m_id;                   per-object constant (const member variables, above)
               constexpr int m_x;                ERROR: only STATIC data members can be constexpr (above)
               static const int s_a{ 1 };        class-wide constant; in-class init only for integral/enum   -> Chapter 15, Section 6
               static constexpr double s_b{};    class-wide compile-time constant of any literal type        -> Chapter 15, Section 6
               static constinit inline int s_c;  class-wide, compile-time initialized, still mutable (C++20) -> F_Constexpr_functions, Section 3
               constexpr Account(...)            constexpr constructor: makes the class a literal type       -> Section 15 of this chapter
               consteval Account(...)            compile-time-only constructor (C++20)                       -> Section 15 of this chapter
               constexpr ~Account()              constexpr destructor (C++20): compile-time RAII             -> Chapter 15, Section 4
               int get() const                   const member function: callable on const objects (above)
               constexpr int get() const         constexpr AND const: callable on constexpr objects at compile-time
               constexpr void set(int)           constexpr but NOT const (C++14+): usable on non-const objects, including
                                                 objects created during constant evaluation (above, "constexpr member
                                                 functions are not implicitly const")
               constexpr Account a{ ... };       constexpr object: implicitly const, so only const member functions
                                                 (and static ones) can be called on it
        -- Class-specific constexpr traps (all in Section 15 of this chapter):
               -- "= default" constructors are constexpr automatically (no keyword needed)
               -- a mutable member of a constexpr object cannot be read at compile-time
               -- a static constexpr member of the class's own type needs an out-of-class inline constexpr definition
               -- literal-type rules: constexpr destructor, constexpr constructor (or aggregate), no volatile members,
                  no virtual bases
        -- Full coverage of constexpr elsewhere:
               -- constexpr variables, constant expressions, compile-time UB detection, inline constexpr -> Chapter 5, Section 2
               -- constexpr references and pointers                                                  -> Chapter 12 (12.3, 12.5)
               -- constexpr / consteval functions, if constexpr, lambdas, constinit, transient allocation -> F_Constexpr_functions
               -- std::vector and constexpr (inside functions only)                                    -> Chapter 16
               -- std::array as the compile-time container                                             -> Chapter 17
               -- constexpr narrowing rules, constexpr initializers, constexpr auto / decltype deduction -> Chapter 10
               -- if constexpr in templates, non-type template parameters, variable templates, TMP       -> Chapter 11
               -- constexpr enums, structs, aggregates, layout checks (sizeof/offsetof)                  -> Chapter 13
               -- constexpr destructors, static constexpr members                                        -> Chapter 15 (15.4, 15.6)
               -- iterators, algorithms, ranges, iterator invalidation at compile time                   -> Chapter 18
               -- new/delete at compile time (transient allocation)                                      -> Chapter 19
               -- function pointers, recursion limits, compile-time-tested argument parsing              -> Chapter 20
               -- constexpr operators, comparisons, <=>, subscript, functors, typecasts, assignment      -> Chapter 21
               -- constexpr move semantics, unique_ptr (C++23), shared_ptr (C++26), constinit            -> Chapter 22
               -- composition, aggregation, association, containers, initializer_list                    -> Chapter 23
               -- derived constructors, construction order, aggregates with bases, MI, mixins, EBO       -> Chapter 24
               -- constexpr virtual functions and destructors, dynamic_cast/typeid, CRTP vs virtual      -> Chapter 25
               -- constexpr class templates, NTTPs, specializations with if constexpr                    -> Chapter 26
               -- noexcept and constexpr, throw in constexpr functions, C++26 constexpr exceptions       -> Chapter 27
               -- Interview summaries for every chapter above                                            -> Interview_Ready_Notes/

4. Public and private members and access specifiers and access functions
    -- Member access : Each member of a class type has a property called an access level that determines who can access that member.
    -- C++ has three different access levels: public, private, and protected. 
    
    -- The members of a struct are public by default. Public members can be accessed by other members of the class type, and by the public.
    -- The term “the public” means outside of the members of a given class type. This includes non-member functions too.

    -- The members of a class are private by default. Private members can be accessed by other members of the class, but can not be accessed by the public.
    -- A class with private members is no longer an aggregate, and therefore can no longer use aggregate initialization.

    -- we can explicitly set the access level of our members by using an access specifier. C++ provides three access specifiers: public:, private:, and protected:.
    
    Access level summary
    +----------------+------------------+----------------+----------------------+---------------------+
    | Access Level   | Access Specifier | Member Access  | Derived Class Access | Public Access       |
    +----------------+------------------+----------------+----------------------+---------------------+
    | Public         | public:          | yes            | yes                  | yes                 |
    +----------------+------------------+----------------+----------------------+---------------------+
    | Protected      | protected:       | yes            | yes                  | no                  |
    +----------------+------------------+----------------+----------------------+---------------------+
    | Private        | private:         | yes            | no                   | no                  |
    +----------------+------------------+----------------+----------------------+---------------------+

    Access level best practices for structs and classes
        -- Classes should generally make member variables private (or protected), and member functions public.
        -- Structs should generally avoid using access specifiers (all members will default to public) to keep structs to be aggregates.

    Access levels work on a per-class basis
        -- A member function can also directly access the private members of ANY other object of the same class type that is in scope.

    -- structs inherit from other class types publicly and classes inherit privately.

    Conditions to be an aggregate (C++20 rules -- the most current):
        1. No private or protected non-static data members.
        2. No user-declared constructors (including =default and =delete in C++20).
        3. No virtual functions.
        4. No virtual, private, or protected base classes.
           (C++11: no base classes at all; C++17+ relaxed to allow public non-virtual base classes.)

    NOTE: "user-declared" vs. "user-provided" -- how the constructor rule evolved:
        -- C++11/14/17: the rule was "no user-PROVIDED constructors".
             A user-provided constructor is one that is user-declared AND not explicitly defaulted or
             deleted on its first declaration.
             Therefore in C++11-17: struct Foo { Foo() = default; }; was STILL an aggregate
             because Foo() = default is not user-PROVIDED.
        -- C++20: the rule was tightened to "no user-DECLARED constructors".
             In C++20: struct Foo { Foo() = default; }; is NO LONGER an aggregate,
             because Foo() is user-declared, even though it's defaulted.
        -- In practice for learncpp purposes: avoid any constructor in structs to keep them aggregates.

        A class with private members or user-declared constructors is no longer an aggregate.
        Therefore, the class cannot use aggregate initialization.
        In such cases, brace initialization will attempt to call a matching constructor.
        If a constructor taking std::initializer_list is defined, it will take precedence over other constructors.

        Examples of losing aggregate status:
            struct A { int x; int y; };            // aggregate -- A a{10, 20}; OK
            struct B { private: int x; int y; };   // NOT aggregate (private members)
            struct C { C() = default; };           // NOT aggregate in C++20 (user-declared ctor)
            struct D { virtual void f(); };        // NOT aggregate (virtual function)
            class  E { public: int x; int y; };   // IS aggregate (class keyword, but public members, no ctors)

    Access Functions
    -- is a trivial public member function whose job is to retrieve or change the value of a private member variable.
    Getters (also sometimes called accessors)
        -- public member functions that return the value of a private member variable.
        -- Getters are usually made const.
    Setters (also sometimes called mutators)
        -- public member functions that set the value of a private member variable.
    Getters should return by value or by const lvalue reference.
        -- Getters should provide “read-only” access to data. Therefore, the best practice is that they should return by 
           either value (if making a copy of the member is inexpensive) or by const lvalue reference (if making a copy of the member is expensive).

5. Member functions returning references to data members
    -- A member function returning a reference should return a reference of the same type as the data member being returned, to avoid unnecessary conversions.

    Rvalue implicit objects and return by reference
        -- An rvalue object is destroyed at the end of the full expression in which it is created. Any references to members of the rvalue object are left dangling at that point.
        -- A reference to a member of an rvalue object can only be safely used within the full expression where the rvalue object is created.

        -- Prefer to use the return value of a member function that returns by reference immediately, to avoid issues with dangling references when the implicit object is an rvalue.
        -- Do not return non-const references to private data members.
        -- Const member functions can’t return non-const references to data members.

6. Encapsulation (The benefits of data hiding)
    Interface /  class interface / public interface
        -- defines how a user of the class type will interact with objects of the class type.
        -- Because only public members can be accessed from outside of the class type, the public members of a class type form its interface.
        -- For this reason, an interface composed of public members is sometimes called a public interface.
        -- An interface is an implicit contract between the author of a class and the user of a class.
        -- If an existing interface is ever changed, any code that uses it may break. Therefore, it is important to ensure the interfaces for our class types are well-designed and stable (don’t change much).
    
     Implementation
        -- The implementation of a class type consists of the code that actually makes the class behave as intended. This includes both the member variables that store data, and the bodies of the
           member functions that contain the program logic and manipulate the member variables.
    
    Data hiding / abstraction
        -- is a technique used to enforce the separation of interface and implementation by hiding (making inaccessible) the implementation of a program-defined data type from users.
        -- data hiding in a C++ is done by making data members private and member functions are public, so that the user can call them.
        -- Structs, on the other hand, should not use data hiding, as having non-public members prevents them from being treated as aggregates.
    
    Encapsulation
        -- The bundling of data and functions in an enclosing container where the functions operate on on instances of that data.
        -- Encapsulation is a pre-requisite for data hiding.

    -- Data hiding make classes easier to use, and reduces complexity by providing public interface to operate on the object of the class.
    -- Data hiding allows us to maintain invariants.

    Class invariants
        -- are conditions that must be true throughout the lifetime of an object in order for the object to
           stay in a valid state.
        -- If an invariant is violated, the object is in an invalid state; further use may cause undefined
           behavior or program logic errors.

        Concrete examples of class invariants:
            BankAccount: balance >= 0       (a negative balance violates the invariant)
            Rectangle:   width > 0 && height > 0
            RGB color:   0 <= red <= 255, 0 <= green <= 255, 0 <= blue <= 255
            Fraction:    denominator != 0
            SortedVector: elements must remain sorted at all times

        Structs cannot enforce invariants because all members are public -- anyone can set
        Fraction.denominator = 0 directly. Classes enforce invariants through:
            1. Private data members (external code cannot modify them directly)
            2. Constructors that validate initial values before storing them
            3. Setters that validate new values before accepting them

        Example -- struct with no invariant protection (BAD):
            struct Fraction { int num; int denom; };  // anyone can set denom = 0
            Fraction f{1, 0};  // compiles fine -- denominator is 0, invariant broken immediately!

        Example -- class that enforces its invariant (GOOD):
            class Fraction {
                int num, denom;
            public:
                Fraction(int n, int d) {
                    if (d == 0) throw std::invalid_argument("denom cannot be 0");
                    num = n; denom = d;
                }
            };

    Invariant lifecycle: Establish, Maintain, Never Externally Observable Broken
        -- Constructor ESTABLISHES the invariant.
             The constructor's job is to bring the object into a valid state from the start.
             If that is impossible (e.g., invalid arguments), it should throw an exception.
        -- Member functions MAINTAIN the invariant.
             Every public member function must leave the object in a valid state when it returns.
             Before a public function returns, the invariant must hold again.
        -- The invariant must hold between any two consecutive public function calls on the object.

    Invariants can be temporarily broken INSIDE a member function (this is normal and expected):
        -- During the execution of a member function, the object may be in an intermediate state
           where the invariant is momentarily violated.
        -- This is acceptable as long as the invariant is fully restored before the function returns.
        -- The key rule: the invariant is NEVER externally observable as broken.
           Example: a swap() that temporarily holds two values in one place before assigning the other.

    Invariants vs. Preconditions vs. Postconditions:
        -- Precondition:  a condition that must be true BEFORE a function is called (on the caller).
                          Example: withdraw(amount) requires amount > 0
        -- Postcondition: a condition that must be true AFTER a function returns.
                          Example: after deposit(x), balance == old_balance + x
        -- Class invariant: a condition that must be true throughout the ENTIRE LIFETIME of an object
                            (before AND after every public operation), not just for a single function.
        -- These are complementary: preconditions and postconditions describe function contracts;
           invariants describe object-level correctness constraints.

    Aggregate vs. class invariant -- the design connection:
        -- An aggregate is suitable when its members can be freely set without breaking validity.
           Example: struct Point { int x; int y; } -- almost any x/y values are valid; little or no invariant.
        -- When a class has a meaningful invariant, encapsulation is necessary.
           Private members prevent arbitrary modification; the constructor and member functions protect state.
        -- Design intuition:
               Aggregate (simple data, public members)  -> direct {} initialization, no invariant enforcement
               Encapsulated class (invariants matter)   -> constructor + member functions protect validity

    -- Data hiding allows us to do better error detection (and handling).
    -- Data hiding makes it possible to change implementation details without breaking existing programs.

    Classes with interfaces are easier to debug
        -- If everyone is able to set the member variable directly, tracking down which piece of code actually modified the member variable to the wrong value can be difficult.
        -- This can involve breakpointing every statement that modifies the member variable -- and there can be lots of them.
        -- However, if a member can only be changed through a single member function, then you can simply breakpoint that single function and watch as each caller changes the value. 
           This can make it much easier to determine who the culprit is.

    -- Prefer a member function when the function needs access to private (or protected) data that should not be exposed.
    -- Prefer a non-member function otherwise (especially for functions that do not modify the state of the object).
    
7. Introduction to constructors
    Constructors
        -- A constructor is a special member function that is automatically called after a class type object is created.
        -- Many new programmers are confused about whether constructors create the objects or not. They do not -- the compiler sets up the memory allocation for the object prior to the constructor call. 
           The constructor is then called on the uninitialized object.
        -- However, if a matching constructor cannot be found for a set of initializers, the compiler will error. So while constructors don’t create objects, the lack of a matching constructor will prevent creation of an object.

        Beyond determining how an object may be created, constructors generally perform two functions:
            -- They typically perform initialization of any member variables (via a member initialization list)
            -- They may perform other setup functions (via statements in the body of the constructor). This might include things such as error checking the initialization values, opening a file or database, etc…

        -- After the constructor finishes executing, we say that the object has been “constructed”, and the object should now be in a consistent, usable state.
    
    Naming constructors
        -- Constructors must have the same name as the class (with the same capitalization). For template classes, this name excludes the template parameters.
        -- Constructors have no return type (not even void).
        -- Constructors are typically part of the interface for your class. So, they are usually public.
    
    Constructor implicit conversion of arguments
        -- the compiler will perform implicit conversion of arguments in a function call (if needed) in order to match a function definition where the parameters are a different type.

    Constructors should not be const
        -- A constructor needs to be able to initialize the object being constructed -- therefore, a constructor must not be const.

    Constructors vs setters
        -- Constructors are designed to initialize an entire object at the point of instantiation.
        -- Setters are designed to assign a value to a single member of an existing object.

8. Constructor member initializer lists
    Member initialization via a member initialization list
        -- To have a constructor initialize members, we do so using a member initializer list (often called a “member initialization list”). 
        -- Do not confuse this with the similarly named “initializer list” that is used to initialize aggregates with a list of values.
        -- You must use a direct form of initialization here (preferably using braces, but parentheses works as well) -- using copy initialization (with an equals) does not work here. 
           Also note that the member initializer list does not end in a semicolon.

    Member initialization order
        -- the members in a member initializer list are always initialized in the order in which they are defined inside the class (not in the order they are defined in the member initializer list).
        -- It’s also a good idea to avoid initializing members using the value of other members (if possible). That way, even if you do make a mistake in the initialization order, it shouldn’t matter because there are no dependencies between initialization values.

    Member initializer list vs default member initializers and constructor function body
        Members can be initialized in a few different ways:
            -- If a member is listed in the member initializer list, that initialization value is used
            -- Otherwise, if the member has a default member initializer, that initialization value is used
            -- Otherwise, the member is default-initialized.

        This means that if a member has both a default member initializer and is listed in the member initializer list for the constructor, 
        the member initializer list value takes precedence.

        -- The statements in the body of the constructor execute after the member initializer list has executed.
        -- Once the member initializer list has finished executing, the object is considered initialized.
        -- Once the function body has finished executing, the object is considered constructed.
        -- Prefer using the member initializer list to initialize your members over assigning values in the body of the constructor.
    
    Detecting and handling invalid arguments to constructors
        -- Inside the body of the constructor, we can use statements, so we have more options for detecting and handling errors. This is a good place to assert or static_assert that the arguments passed in are semantically valid, 
           but that doesn’t actually handle runtime errors in a production build.

        -- In such constructors failure cases, Throwing an exception is good idea.
        -- If exceptions aren’t possible or desired, Instead of letting the user create the class directly, provide a function that either returns an instance of the class or something that indicates failure.
           createObject() function returns a std::optional<Fraction> that optionally contains a valid Object.
    
9. Default constructors and default arguments
    -- A default constructor is a constructor that accepts no arguments.

    Value initialization vs default initialization for class types
        -- If a class type has a default constructor, both value initialization and default initialization will call the default constructor.
        -- Prefer value initialization over default initialization for all class types.
    
    Constructors with default arguments
        -- As with all functions, the rightmost parameters of constructors can have default arguments.
        -- If all of the parameters in a constructor have default arguments, the constructor is a default constructor (because it can be called with no arguments).

    Overloaded constructors
        -- A corollary of the above is that a class should only have one default constructor. If more than one default constructor is provided, the compiler will be unable to disambiguate which should be used.

    An implicit default constructor
        -- If a non-aggregate class type object has no user-declared constructors, the compiler will generate a public default constructor.
        -- So that the class can be value or default initialized.
    
    Using = default to generate an explicitly defaulted default constructor
        -- we can instead tell the compiler to generate a default constructor for us. This constructor is called an explicitly defaulted default constructor.
           it can be generated by using the = default syntax.

    -- If we have any user-defined constructor(other than default constructor), an implicit default constructor would not normally be generated.
    -- Prefer an explicitly defaulted default constructor (= default) over a default constructor with an empty body.

    Explicitly defaulted default constructor vs empty user-defined constructor
        -- When value initializing a class, if the class has a user-defined default constructor, the object will be default initialized.
        -- if the class has a default constructor that is not user-provided (that is, a default constructor that is either implicitly defined, or defined using = default), the object will be zero-initialized before being default initialized.
        -- Practical implication: with = default or implicit constructor + value-init (MyClass obj{}), members without initializers will be zero-initialized (e.g., int members = 0). With a user-provided default constructor + value-init, members without explicit initialization in the constructor body or member initializer list are left uninitialized.
    
    -- Only create a default constructor when it makes sense

10. Delegating constructors
    -- Constructors are allowed to call other functions, including other member functions of the class.
    -- Constructors should not be called directly from the body of another function. Doing so will either result in a compilation error, or will direct-initialize a temporary object.
    -- If you do want a temporary object, prefer list-initialization (which makes it clear you are intending to create an object).

    Delegating constructors
        -- Constructors are allowed to delegate (transfer responsibility for) initialization to another constructor from the same class type. This process is sometimes called constructor chaining and such constructors are called delegating constructors.
        -- First, a constructor that delegates to another constructor cannot have any member initializers in its member initializer list -- delegation and member initialization are mutually exclusive in the MIL. However, the constructor body can still contain statements. So your constructors can delegate or initialize (via MIL), but not both.
        -- Second, it’s possible for one constructor to delegate to another constructor, which delegates back to the first constructor. This forms an infinite loop, and will cause your program to run out of stack space and crash. You can avoid this by ensuring all of your constructors resolve to a non-delegating constructor.
        -- If you have multiple constructors, consider whether you can use delegating constructors to reduce duplicate code.
        
        Reducing constructors using default arguments.
            -- Members for which the user must provide initialization values should be defined first (and as the leftmost parameters of the constructor). 
               Members for which the user can optionally provide initialization values (because the default values are acceptable) should be defined second (and as the rightmost parameters of the constructor). 


11. Temporary class objects
        -- A temporary object (sometimes called an anonymous object or an unnamed object) is an object that has no name and exists only for the duration of a single expression.
        -- Creating temporary objects via direct initialization.

        Temporary objects and return by value
            -- When a function returns by value, the object that is returned is a temporary object (initialized using the value or object identified in the return statement).

        static_cast vs explicit instantiation of a temporary object
            -- static_cast<int>(c) returns a temporary int that is direct-initialized with the value of c. int { c } creates a temporary int that is list-initialized with the value of c.
               Either way, we get a temporary int initialized with the value of c, which is what we want.
        
        -- Prefer static_cast when converting to a fundamental type, and a list-initialized temporary when converting to a class type.
        
        -- Prefer static_cast to create a temporary object when any of the following are true:
            -- We need to perform a narrowing conversion.
            -- We want to make it really obvious that we’re converting to a type that will result in some different behavior (e.g. a char to an int).
            -- We want to use direct-initialization for some reason (e.g. to avoid list constructors taking precedence).

        -- Prefer creating a new object (using list initialization) to create a temporary object when any of the following are true:
            -- We want to use list-initialization (e.g. for the protection against narrowing conversions, or because we need to invoke a list constructor).
            -- We need to provide additional arguments to a constructor to facilitate the conversion.

12. Introduction to the copy constructor
    The copy constructor
        -- A copy constructor is a constructor that is used to initialize an object with an existing object of the same type.
        -- C++ will create a public implicit copy constructor for you. By default, the implicit copy constructor will do memberwise initialization. This means each member will be initialized using the corresponding member of the class passed in as the initializer.
        -- We know that Access controls work on a per-class basis (not a per-object basis). This means the member functions of a class can access the private members of any class object of the same type.
           We use that to our advantage in the copy constructor in order to directly access the private members of the parameter object of the same type.
        -- A copy constructor should not do anything other than copy an object. This is because the compiler may optimize the copy constructor out in certain cases.
        -- Copy constructors should have no side effects beyond copying.
        -- Prefer the implicit copy constructor, unless you have a specific reason to create your own.
        -- If you write your own copy constructor, the parameter must be an lvalue reference (almost always a const lvalue reference: const MyClass&).
        -- Why can't a copy constructor take its parameter by value (MyClass(MyClass other))?
           Because passing by value copies the argument into the parameter, which invokes the copy constructor, which requires passing by value, which invokes the copy constructor... causing infinite compile-time recursion! Therefore, C++ strictly disallows pass-by-value copy constructors.

        Pass by value and the copy constructor
            -- When an object is passed by value, the argument is copied into the parameter. When the argument and parameter are the same class type, the copy is made by implicitly invoking the copy constructor.
        
        Return by value and the copy constructor
            -- When the return type and the return value are the same class type, the temporary object is initialized by implicitly invoking the copy constructor.

        Using = default to generate a default copy constructor
            -- If a class has no copy constructor, the compiler will implicitly generate one for us. If we prefer, we can explicitly request the compiler create a default copy constructor for us using the = default syntax.

        Using = delete to prevent copies
            -- Occasionally we run into cases where we do not want objects of a certain class to be copyable. We can prevent this by marking the copy constructor function as deleted, using the = delete syntax.

        -- The rule of three is a well known C++ principle that states that if a class requires a user-defined copy constructor, destructor, or copy assignment operator, then it probably requires all three. In C++11, this was expanded to the rule of five, which adds the move constructor and move assignment operator to the list.
           Not following the rule of three/rule of five is likely to lead to malfunctioning code. We’ll revisit the rule of three and rule of five when we cover dynamic memory allocation.

13. Class initialization and copy elision
    -- In modern C++, copy initialization, direct initialization, and list initialization essentially do the same thing -- they initialize an object.
    There are three key differences between the initialization forms:
        -- List initialization disallows narrowing conversions.
        -- Copy initialization only considers non-explicit constructors/conversion functions. 
        -- List initialization prioritizes matching list constructors over other matching constructors.

    -- In constructor member initializer lists, we can only use direct forms of initialization (direct initialization, direct list initialization), not copy initialization.

    Copy elision
        -- is a compiler optimization technique that allows the compiler to remove unnecessary copying of objects. In other words, in cases where the compiler would normally call a copy constructor, the compiler is free to rewrite the code to avoid the call to the copy constructor altogether. 
           When the compiler optimizes away a call to the copy constructor, we say the constructor has been elided.
        -- Unlike other types of optimization, copy elision is exempt from the “as-if” rule. 
        -- Copy constructors should not have side effects other than copying -- if the compiler elides the call to the copy constructor, the side effects won't execute, and the observable behavior of the program will change.
        -- Copy elision has two common forms: RVO (Return Value Optimization) -- when a temporary object is returned directly, and NRVO (Named Return Value Optimization) -- when a named local variable is returned.
        -- Guaranteed (Mandatory) Copy Elision (since C++17):
           In C++17 and later, copy elision when initializing an object from a prvalue (such as returning an unmaterialized temporary object via RVO) is MANDATORY and guaranteed by the language standard, not merely an optional compiler optimization.
           Because no copy or move constructor is ever called, the class does not even need to have an accessible copy or move constructor for guaranteed elision to occur!
           In contrast, Named Return Value Optimization (NRVO) remains an optional optimization that compilers are permitted (but not required) to perform.
        
14. Converting constructors and the explicit keyword
    Converting constructors
        -- A constructor that can be used to perform an implicit conversion is called a converting constructor. 
        -- By default, all constructors are converting constructors.
        -- In C++98, only single-argument constructors could be converting constructors. Since C++11 (list initialization), constructors taking MULTIPLE parameters can also act as converting constructors when an object is initialized using a braced initializer list (e.g. Foo f = { 1, 2.0 };). Marking such constructors explicit prevents this implicit list conversion.
        -- Only one user-defined conversion may be applied.
        -- An implicit conversion (that would otherwise use a converting constructor) can be made explicit at the call site by using direct initialization or direct list initialization instead of copy initialization.
    
    The explicit keyword
        -- we can use the explicit keyword to tell the compiler that a constructor should not be used as a converting constructor.
        -- For constructors with a separate declaration (inside the class) and definition (outside the class), the explicit keyword is used only on the declaration.
        -- Explicit constructors can be used for direct and direct list initialization.
        
        Return by value and explicit constructors.
            -- When we return a value from a function, if that value does not match the return type of the function, an implicit conversion will occur. Just like with pass by value, such conversions cannot use explicit constructors.
        
        Best practices for use of explicit
            -- The modern best practice is to make any constructor that will accept a single argument explicit by default. This includes constructors with multiple parameters where most or all of them have default values. 
            -- If such a conversion is actually desired in a particular case, it is trivial to convert the implicit conversion into an explicit definition using direct list initialization.
            -- If an implicit conversion between types is both semantically equivalent and performant, you can consider making the constructor non-explicit.
            -- Do not make copy or move constructors explicit, as these do not perform conversions.

        Conditionally explicit constructors with explicit(bool) (since C++20)
            -- C++20 introduced the explicit(bool) specifier, which allows a constructor to be conditionally explicit based on a compile-time boolean expression.
            -- explicit(true) behaves identically to explicit (non-converting constructor).
            -- explicit(false) behaves identically to omitting explicit (converting constructor).
            -- This is widely used in standard library templates (e.g. std::pair, std::optional) where a wrapper constructor is explicit if and only if the wrapped type's constructor is explicit.

15. Constexpr aggregates and classes
    (constexpr variables and constant expressions: Chapter 5, Section 2. constexpr functions, consteval, constinit:
     F_Constexpr_functions. constexpr in the class context, summarized: Section 3 of this chapter.)
    Constexpr aggregates
        -- aggregates implicitly support constexpr.
           More precisely: an aggregate is a literal type (so it can be constexpr) when all of its members are literal types
           and its destructor is constexpr (implicitly true for the compiler-generated one). An aggregate with a
           non-literal member (e.g. a member whose constructors are not constexpr, or a volatile member) is not.
    Constexpr class objects and constexpr constructors
    Literal type
        -- is any type for which it might be possible to create an object within a constant expression.
        -- Put another way, an object can’t be constexpr unless the type qualifies as a literal type.
        -- Non-aggregate does not qualify to be Literal type if its constructor isn't a constexpr.
           More precisely: a non-aggregate class needs at least ONE constexpr constructor that is not a copy/move constructor.
        Nomenclature
        -- A literal and a literal type are distinct (but related) things. 
        -- A literal is a constexpr value that is inserted into the source code. 
        -- A literal type is a type that can be used as the type of a constexpr value. 

        -- A literal always has a literal type. However, a value or object with a literal type need not be a literal.

        Some Examples
        -- Scalar types (those holding a single value, such as fundamental types and pointers)
        -- Reference types
        -- Most aggregates
        -- Classes that have a constexpr constructor
        Full rules for a class type to be a literal type (C++20)
            1. Its destructor is constexpr. A trivial (compiler-generated, does-nothing) destructor counts.
               Before C++20 the destructor had to be trivial: any user-written destructor made the type non-literal.
               (constexpr destructors: Chapter 15, Section 4.)
            2. It is an aggregate, a lambda closure type, OR it has at least one constexpr constructor that is not a
               copy/move constructor.
            3. Every non-static data member and every base class is a non-volatile literal type.
            -- Constructors of classes with VIRTUAL base classes can never be constexpr (still true in C++26).
            -- Arrays of literal types are literal types.
            -- There is no reliable trait to test this: std::is_literal_type was deprecated in C++17 and removed in C++20.
               Test by creating a constexpr object.
            -- C++20 library effect: std::string and std::vector have constexpr destructors (GCC 12+), so an aggregate holding
               a std::string becomes a literal type that can be used inside constant evaluation. A constexpr VARIABLE of it is
               still limited by "no heap memory may survive the evaluation" (Chapter 5, Constexpr strings).
    -- If you want your class to be able to be evaluated at compile-time, make your member functions and constructor constexpr.
    -- Implicitly defined constructors are constexpr if they can be defined as such. Explicitly defaulted constructors must be explicitly defined as constexpr.
       ⚠️ Correction: explicitly defaulted constructors do NOT need the constexpr keyword. A constructor defaulted on its first
       declaration (Point() = default;) is constexpr automatically if it can be, exactly like an implicit one. Writing
       "constexpr Point() = default;" is allowed and documents the intent. "If it can be" means every member and base gets a
       constexpr initialization; a member whose default constructor is not constexpr makes the defaulted constructor
       non-constexpr, and the class is then not a literal type (unless another constexpr constructor exists).
    -- Member initialization in a constexpr constructor:
           -- Before C++20: EVERY member had to be initialized (member initializer list or default member initializer).
              "constexpr S() {}" with an uninitialized int member was an error ("must be initialized by mem-initializer").
           -- C++20: a member may be left uninitialized, as long as it is assigned before anything reads it during constant
              evaluation ("accessing uninitialized member" otherwise). A constexpr OBJECT still needs every member initialized.
    -- Constexpr is part of the interface of the class, and removing it later will break callers who are calling the function in a constant context.
    -- Constexpr members may be needed with non-constexpr/non-const objects.
    -- When a constexpr function is evaluating in a compile-time context, only constexpr functions can be called.
    -- Constexpr member functions may be const or non-const.
       (constexpr member functions were implicitly const in C++11; since C++14 they are not. See Section 3.)
    -- A constexpr object is implicitly const, so only const member functions can be called on it.
    -- If a member function is defined outside the class with constexpr, its declaration inside the class must also say
       constexpr (otherwise: "redeclaration differs in 'constexpr' from previous declaration").
    -- static member functions can be constexpr (Class::fn() usable in constant expressions).
    -- Member function chaining through *this works at compile-time (C++14).
    Constexpr non-const member functions can change data members.
        -- A non-const member function can modify members of non-const objects.
        -- A constexpr member function can be called in either runtime contexts or compile-time contexts.

    -- Constexpr functions that return const references (or pointers).
        constexpr const int& getX() const { return m_x; }

    -- A member function that returned a const pointer to const instead might look something like this.
        constexpr const int* const getXPtr() const { return &m_x; }
       Note: the second const (top-level const on the returned pointer VALUE) is ignored by the compiler; -Wextra warns
       "type qualifiers ignored on function return type". Write: constexpr const int* getXPtr() const { return &m_x; }
    Class templates and constexpr
        -- Before C++23, if a constexpr member function of a class template cannot be constexpr for a particular template
           argument (e.g. Wrapper<std::string>::get() copies a std::string in C++17), it is silently treated as non-constexpr
           for that type. There is no error until that call is used where a constant expression is required.
           (C++23 P2448 made "constexpr that can never be constant-evaluated" legal for all functions.)
    consteval constructors (C++20)
        -- A consteval constructor is an immediate function: every construction must be a constant expression.
        -- The OBJECT does not have to be constexpr. It can be an ordinary runtime variable; only the constructor call runs
           at compile-time. Combined with throw, invalid arguments become compile errors:
               class Percent
               {
                   int m_value{};
               public:
                   consteval Percent(int v) : m_value{ v } { if (v < 0 || v > 100) throw std::out_of_range{ "bad" }; }
                   constexpr int get() const { return m_value; }
               };
               Percent tax{ 18 };          // OK, ordinary object
               // Percent bad{ 150 };      // compile ERROR
               // Percent p{ userInput };  // compile ERROR: argument is not a constant expression
        -- std::format uses this technique (C++20) to check format strings at compile-time.
    mutable members and constexpr objects
        -- Reading a mutable member of a constexpr object is NOT a constant expression ("mutable 'Cache::hits' is not usable
           in a constant expression"), because it may change at runtime. Its other members can be read normally.
        -- A mutable member of an object created INSIDE the constant evaluation can be read and modified (its whole lifetime
           is inside the evaluation). g++ 11 wrongly rejects this; GCC 14 accepts it.
    static constexpr data member of the class's own type
        -- Inside its own definition the class is incomplete, so "static constexpr Point origin{ 0, 0 };" inside struct Point
           is an error ("has incomplete type").
        -- Fix (C++17): declare it inside the class, define it after the class:
               struct Point { int x{}, y{}; static const Point origin; };
               inline constexpr Point Point::origin{ 0, 0 };
        -- (Other static constexpr members, and why they are implicitly inline since C++17: Chapter 15, Section 6.)
    Operators, copies and virtual functions
        -- Overloaded operators can be constexpr (Chapter 21). Defaulted comparisons (C++20: operator== and operator<=> = default)
           are constexpr automatically when possible.
        -- User-defined literals can be constexpr: constexpr Meters operator""_km(long double km) { return Meters{ km * 1000 }; }
        -- Implicit copy/move constructors and assignment operators are constexpr when possible: constexpr objects can be copied
           into other constexpr objects, and objects created during constant evaluation can be assigned.
        -- C++20: virtual functions can be constexpr and virtual dispatch works at compile-time. A constexpr function may
           override a non-constexpr one and vice versa, but the function called at compile time must be constexpr.
           (g++ 11 bug: when the base destructor is virtual, the derived class's implicit or "= default" destructor is
           rejected in constant evaluation, "used before its definition". Workaround: "constexpr ~Derived() override {}".
           GCC 14 accepts it. Full coverage: Chapter 25.)
        