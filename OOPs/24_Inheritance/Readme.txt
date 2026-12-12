1 — Introduction to inheritance
    -- Inheritance involves creating new objects by directly acquiring the attributes and behaviors of other objects and then extending or specializing them.

2 — Basic inheritance in C++
    -- Inheritance in C++ takes place between classes. In an inheritance (is-a) relationship.
    -- The class being inherited from is called the parent class, base class, or superclass.
    -- The class doing the inheriting is called the child class, derived class, or subclass.
    -- we use a colon, the word “public/protected/private”, and the name of the class we wish to inherit from.

    Inheritance chains
        -- It’s possible to inherit from a class that is itself derived from another class. 
        -- By constructing such inheritance chains, we can create a set of reusable classes that are very general (at the top) and become progressively more specific at each level of inheritance.

    Why is this kind of inheritance useful?
        -- Inheriting from a base class means we don’t have to redefine the information from the base class in our derived classes. 
           We automatically receive the member functions and member variables of the base class through inheritance, and then simply add the additional functions or member variables we want. 
           This not only saves work, but also means that if we ever update or modify the base class (e.g. add new functions, or fix a bug), all of our derived classes will automatically inherit the changes.

3 — Order of construction of derived classes
    -- Because Derived inherits functions and variables from Base, we may assume that the members of Base are copied into Derived. 
       However, this is not true. Instead, we can consider Derived as a two part class: 
        -- one part Derived, and one part Base.
    -- When C++ constructs derived objects, it does so in phases. 
        First, the most-base class (at the top of the inheritance tree) is constructed. 
        Then each child class is constructed in order, until the most-child class (at the bottom of the inheritance tree) is constructed last.
    -- So, when we instantiate an instance of Derived, 
        first the Base portion of Derived is constructed (using the Base default constructor). 
        Once the Base portion is finished, the Derived portion is constructed (using the Derived default constructor). 
    -- The child class often uses variables and functions from the parent, but the parent class knows nothing about the child. 
       Instantiating the parent class first ensures those variables are already initialized by the time the derived class is created and ready to use them.
    
    Order of construction for inheritance chains
        -- In the cases where the classes are derived from other classes, which are themselves derived from other classes,
           C++ always constructs the “first” or “most base” class first. It then walks through the inheritance tree in order and constructs each successive derived class.

    Order of construction at compile time (constexpr)
        -- The order is the same during constant evaluation. With constexpr constructors (C++11/14) and constexpr
           destructors (C++20) that log into an array, static_assert can prove: A, B, C constructed, then C, B, A destroyed.
        -- (Example: 24_1_Order_of_construction_of_derived_classes/2_constexpr_order_of_construction.cpp)

4 — Constructors and initialization of derived classes
    -- The only real difference between this case and the non-inherited case is that before the Derived constructor can do anything substantial, the Base constructor is called first. 
       The Base constructor sets up the Base portion of the object, control is returned to the Derived constructor, and the Derived constructor is allowed to finish up its job.
    
        Initializing base class members
            -- C++ prevents classes from initializing inherited member variables in the member initializer list of its constructor.
            
            Why does C++ do this? 
            The answer has to do with const and reference variables. Consider what would happen if member(s) of base class were const. 
            Because const variables must be initialized with a value at the time of creation, the base class constructor must set its value when the variable is created. 
            However, when the base class constructor finishes, the derived class constructor’s member initializer lists are then executed. 
            Each derived class would then have the opportunity to initialize that variable, potentially changing its value! 
            By restricting the initialization of variables to the constructor of the class those variables belong to, C++ ensures that all variables are initialized only once.

            -- However, inherited variables can still have their values changed in the body of the constructor using an assignment unless they are const/reference members.
            -- Fortunately, C++ gives us the ability to explicitly choose which Base class constructor will be called! To do this, simply add a call to the Base class constructor in the member initializer list of the derived class.
            -- Note that it doesn’t matter where in the Derived constructor member initializer list the Base constructor is called -- it will always execute first.

        -- Private members can only be accessed by member functions of the same class. Note that this means derived classes can not access private members of the base class directly! Derived classes will need to use access functions to access private members of the base class.
        
        Inheritance chains
            -- It is worth mentioning that constructors can only call constructors from their immediate parent/base class.
                Example : Consequently, the C constructor could not call or pass parameters to the A constructor directly. The C constructor can only call the B constructor (which has the responsibility of calling the A constructor). 
        
        Destructors
        -- When a derived class is destroyed, each destructor is called in the reverse order of construction. In the above example, when c is destroyed, the C destructor is called first, then the B destructor, then the A destructor.
        -- If your base class has virtual functions, your destructor should also be virtual, otherwise undefined behavior will result in certain cases. 

        -- When constructing a derived class, the derived class constructor is responsible for determining which base class constructor is called. If no base class constructor is specified, the default base class constructor will be used.

        Inheriting constructors (C++11)
            -- If a derived class does not introduce new member variables needing custom constructor parameters (or if those members have default member initializers), writing forwarding constructors for every base constructor is tedious boilerplate.
            -- In C++11 and newer, you can inherit all constructors from the base class using:
                   using Base::Base;
            -- This makes all non-default base class constructors available to construct derived class objects directly.
            -- Note that inherited constructors will initialize base members via the selected base constructor, and any derived class members will receive their default member initializers.
            -- Default, copy, and move constructors are not inherited; they are generated or handled by standard class rules.

    constexpr constructors in derived classes
        -- A derived constexpr constructor calls its base constructor in the member initializer list, as usual. That base
           constructor must be constexpr too, and every base must be a literal type, or no constexpr object can be made.
               -- C++20 and earlier: a constexpr constructor calling a non-constexpr base constructor is an error at its
                  definition ("call to non-constexpr function").
               -- C++23 (P2448): the definition is allowed, but a constexpr object still cannot be created with it.
        -- Inherited constructors (using Base::Base;) keep the base constructor's constexpr and explicit properties. Derived
           members get their default member initializers.
        -- C++17: a class with public, non-virtual bases and no user-declared constructors or virtual functions is still an
           AGGREGATE. The base is initialized first:
               struct Point2D { int x{}; int y{}; };
               struct Point3D : Point2D { int z{}; };
               constexpr Point3D p{ { 1, 2 }, 3 };    // or { 1, 2, 3 } with brace elision
        -- C++20 designated initializers can only name the class's own members: Point3D{ .z = 3 } is OK (the base is
           value-initialized), Point3D{ .x = 1, .z = 3 } does not compile ("has no non-static data member named 'x'").
        -- (Example: 24_2_Constructors_n_initialization_of_derived_classes/4_constexpr_derived_constructors.cpp)

5 — Inheritance and access specifiers
    -- Private members can only be accessed by member functions of the same class or friends. This means derived classes can not access private members of the base class directly.

    The protected access specifier
        -- The protected access specifier allows the members declared under it to be accessed by 
            -- the class’s own member functions,
            -- its friends,
            -- its derived classes.
        -- However, protected members are not accessible from outside the class.
    
    So when should I use the protected access specifier?
        -- In general, it’s better to make your members private if you can, and only use protected when derived classes are planned and the cost to build and maintain an interface to those private members is too high.
        -- Favor private members over protected members.

    Different kinds of inheritance, and their impact on access
        -- If we do not choose an inheritance type, C++ defaults to private inheritance (just like members default to private access if you do not specify otherwise).
        -- when members are inherited, the access specifier for an inherited member may be changed (in the derived class only) depending on the type of inheritance used. 
           Put another way, members that were public or protected in the base class may change access specifiers in the derived class.
        
        Keep in mind the following rules as we step through the examples:
            -- A class can always access its own (non-inherited) members.
            -- The public accesses the members of a class based on the access specifiers of the class it is accessing.
            -- A derived class accesses inherited members based on the access specifier inherited from the parent class. This varies depending on the access specifier and type of inheritance used.

        Public inheritance
        -- When you inherit a base class publicly, inherited public members stay public, and inherited protected members stay protected. 
           Inherited private members, which were inaccessible because they were private in the base class, stay inaccessible.
        -- Use public inheritance unless you have a specific reason to do otherwise.

        Protected inheritance
        -- Protected inheritance is the least common method of inheritance. It is almost never used, except in very particular cases.
        -- With protected inheritance, the public and protected members become protected, and private members stay inaccessible.

        Private inheritance
        -- With private inheritance, all members from the base class are inherited as private.
        -- The protected and public members become private, and private members stay inaccessible.
        -- Private inheritance can be useful when the derived class has no obvious relationship to the base class, 
           but uses the base class for implementation internally. In such a case, we probably don’t want the public interface of the base class to be exposed through objects of the derived class.
        
    Final Summary
    -- First, a class (and friends) can always access its own non-inherited members. The access specifiers only affect whether outsiders and derived classes can access those members.
    -- Second, when derived classes inherit members, those members may change access specifiers in the derived class. This does not affect the derived classes’ own (non-inherited) members (which have their own access specifiers). 
       It only affects whether outsiders and classes derived from the derived class can access those inherited members.
    
    +-----------------------------+-------------------------------+-------------------------------+-------------------------------+
    | Access specifier            | Access specifier when         | Access specifier when         | Access specifier when         |
    | in base class               | inherited publicly            | inherited privately           | inherited protectedly         |
    +-----------------------------+-------------------------------+-------------------------------+-------------------------------+
    | Public                      | Public                        | Private                       | Protected                     |
    | Protected                   | Protected                     | Private                       | Protected                     |
    | Private                     | Inaccessible                  | Inaccessible                  | Inaccessible                  |
    +-----------------------------+-------------------------------+-------------------------------+-------------------------------+

6 — Adding new functionality to a derived class
    -- For an example, getValue() function has been defined in Derived class with public access specifier, then, Base doesn't have access to the function.
       This is because there is no getValue() function in Base. Function getValue() belongs to Derived. Because Derived is-a Base, Derived has access to stuff in Base. 
       However, Base does not have access to anything in Derived.
    
7 — Calling inherited functions and overriding behavior
    -- When a member function is called on a derived class object, the compiler first looks to see if any function with that name exists in the derived class. 
       If so, all overloaded functions with that name are considered, and the function overload resolution process is used to determine whether there is a best match. 
       If not, the compiler walks up the inheritance chain, checking each parent class in turn in the same way.
    -- Put another way, the compiler will select the best matching function from the most-derived class with at least one function with that name.

    Calling a base class function and Redefining behaviors
        -- Note that when you redefine a function in the derived class, the derived function does not inherit the access specifier of the function with the same name in the base class. 
           It uses whatever access specifier it is defined under in the derived class. Therefore, a function that is defined as private in the base class can be redefined as public in the derived class, or vice-versa!
    
    Calling Base function using scope resolution operator
        -- In case, if we want to have a derived function call a base function of the same name, simply do a normal function call, but prefix the function with the scope qualifier of the base class. 
           Calling such function without a scope resolution qualifier would default to the same function in the Derived class. This would cause Derived function to call itself, which would lead to an infinite recursion.
        
        Note:
        There’s one bit of trickiness that we can run into when trying to call friend functions in base classes, such as operator<<. 
        Because friend functions of the base class aren’t actually part of the base class, using the scope resolution qualifier won’t work. 
        Instead, we need a way to make our Derived class temporarily look like the Base class so that the right version of the function can be called.
        Solution: Use static_cast<const Base&>(derived_object) to upcast the Derived object to a Base reference, which enables argument-dependent lookup and overload resolution to invoke the Base friend function.

    Overload resolution in derived classes and name hiding
        -- The compiler looks up function names scope by scope from most-derived upward. As soon as it finds a scope with at least one matching function name, it stops searching further up the inheritance hierarchy!
        -- Critical consequence: If a derived class defines ANY function with the same name as a base class function, ALL overloads of that name in the base class are hidden—even if their signatures (parameters) are completely different.
        -- For example, if Base has print(int) and print(double), and Derived adds print(double), calling d.print(5) will NOT call Base::print(int). Instead, it calls Derived::print(double) by converting 5 to 5.0, because Base::print is hidden!
        -- To make all base class overloads with that name participate in overload resolution alongside the derived class's functions, use a using-declaration in Derived:
               using Base::print;
        -- This brings all overloads of Base::print into Derived's scope so normal overload resolution can select the true best match.

    Proving lookup rules with constexpr
        -- Name lookup, hiding and overload resolution happen at compile time, so constexpr functions that return "which
           function ran" let static_assert document them:
               static_assert(Hiding{}.print(5) == 3);        // Derived::print(double) hides Base::print(int)
               static_assert(Hiding{}.Base::print(5) == 1);  // qualified call finds the base overload
               static_assert(Unhiding{}.print(5) == 1);      // using Base::print; brings it back
        -- A derived "= delete" function or a member made private with a using-declaration (Section 8) is rejected at
           compile time, but the base version is still reachable through Base:: or a Base&.
        -- (Example: 24_4_Calling_inherited_functions_n_overriding_behavior/8_constexpr_name_hiding_and_base_calls.cpp)
    
8 — Hiding inherited functionality
    Changing an inherited member’s access level
        -- C++ gives us the ability to change an inherited member’s access specifier in the derived class. 
           This is done by using a using declaration to identify the (scoped) base class member that is having its access changed in the derived class, under the new access specifier.
        -- We can only change the access specifiers of base members the derived class would normally be able to access. 
           Therefore, we can never change the access specifier of a base member from private to protected or public, because derived classes do not have access to private members of the base class.
    
    Hiding functionality
        -- In a derived class, it is possible to hide functionality that exists in the base class, so that it can not be accessed through the derived class. 
           This can be done simply by changing the relevant access specifier.
        -- However, it is worth noting that while public member of base can be made private in the Derived class, it is still public in the Base class. 
           Therefore the encapsulation of the member in Derived can still be subverted by casting to Base& and directly accessing the member.
           The member can be variable, function(the function can be virtual function too)
        -- Perhaps surprisingly, given a set of overloaded functions in the base class, there is no way to change the access specifier for a single overload. You can only change them all.
    
    Deleting functions in the derived class
        -- We can also mark member functions as deleted in the derived class, which ensures they can’t be called at all through a derived object.
        -- Note that the Base version of the function is still accessible though. 
           We can call the function either with Base scope resolution(Base::) operator or by casting to Base.

9 — Multiple inheritance
    Multiple inheritance
        -- Multiple inheritance enables a derived class to inherit members from more than one parent.
        -- To use multiple inheritance, simply specify each base class (just like in single inheritance), separated by a comma.

    Mixins
        -- A mixin (also spelled “mix-in”) is a small class that can be inherited from in order to add properties to a class. 
           The name mixin indicates that the class is intended to be mixed into other classes, not instantiated on its own.
        -- Because mixins are designed to add functionality to the derived class, not to provide an interface, mixins typically do not use virtual functions (covered in the next chapter).
        -- Instead, if a mixin class needs to be customized to work in a particular way, templates are typically used. For this reason, mixin classes are often templatized.
        -- Perhaps surprisingly, a derived class can inherit from a mixin base class using the derived class as a template type parameter. 
           Such inheritance is called Curiously Recurring Template Pattern (CRTP for short), which looks like this,
                // The Curiously Recurring Template Pattern (CRTP)

                template <class T>
                class Mixin
                {
                    // Mixin<T> can use template type parameter T to access members of Derived
                    // via (static_cast<T*>(this))
                };

                class Derived : public Mixin<Derived>
                {
                };

    Problems with multiple inheritance
        -- Increase the complexity of programs and make them a maintenance nightmare.
        -- Ambiguity can result when multiple base classes contain a function with the same name.
        -- Though, there is a way to work around Ambiguity problem (explicitly specifying which version we meant to call using class as prefix),
           The potential for naming conflicts increases exponentially as you inherit more classes, and each of these naming conflicts needs to be resolved explicitly.
        -- More serious is the diamond problem.
            -- This occurs when a class multiply inherits from two classes which each inherit from a single base class. 
               This leads to a diamond shaped inheritance pattern where the most-derived class receives two duplicate copies of the topmost base class, causing ambiguity and wasted memory.
            -- C++ provides virtual base classes (virtual inheritance: class B : virtual public A) to solve this by ensuring only one shared instance of the base class exists in the inheritance hierarchy.
    
    Is multiple inheritance more trouble than it’s worth?
        -- Most of the problems that can be solved using multiple inheritance can be solved using single inheritance as well. 
        -- But, there are times and situations when multiple inheritance is the best way to proceed. 
           However, multiple inheritance should be used extremely judiciously.
        -- Many C++ standard libraries use multiple inheritance. 
            Example : std::iostream (and so std::fstream and std::stringstream) inherits from both std::istream and std::ostream.
                      (std::cin and std::cout themselves are std::istream / std::ostream, which use single, virtual inheritance from std::ios.)
        
        -- Avoid multiple inheritance unless alternatives lead to more complexity.

    Multiple inheritance, mixins and constexpr
        -- Non-virtual multiple inheritance works in constexpr. Bases are constructed in declaration order, and converting a
           Derived* to its second base adjusts the pointer; the round trip with static_cast can be checked by static_assert.
        -- Ambiguous names are still compile errors; qualify them (d.Left::id()).
        -- CRTP mixins use static_cast<const Derived&>(*this), which is a constant expression, so mixin code can be constexpr.
        -- Empty base optimization (EBO): an empty base (such as a stateless mixin) takes no space, so
           static_assert(sizeof(Price) == sizeof(int)) holds. C++20 [[no_unique_address]] does the same for an empty member.
        -- Virtual inheritance blocks constexpr constructors up to C++23 (C++26 P3533 lifts it): Chapter 25, Section 8.
        -- (Example: 24_6_Multiple_inheritance/3_constexpr_multiple_inheritance_and_mixins.cpp)