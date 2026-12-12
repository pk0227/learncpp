=================================================================
📘 C++ NUMERAL SYSTEMS & LITERALS
=================================================================

    🔹 1 — INTEGER BASES & LITERAL PREFIXES
    -------------------------------------------------------------
        - Decimal (base 10): Default numbers with no prefix (0–9)
        - Hexadecimal (base 16): Prefix 0x or 0X (digits 0–9, a–f, A–F)
        - Octal (base 8): Prefix 0 (digits 0–7)
          ⚠️ WARNING: A leading zero indicates an octal literal in C++ (e.g. 044 is decimal 36, not 44)!
        - Binary (base 2): Prefix 0b or 0B (digits 0–1, introduced in C++14)

    🔹 2 — DIGIT SEPARATORS (C++14)
    -------------------------------------------------------------
        - Single quote (') can be used as a digit separator to make large literals readable:
          int million { 1'000'000 };
          int binaryByte { 0b1010'0101 };
          int hexWord { 0x00FF'AABB };

    🔹 3 — OUTPUTTING BINARY WITH std::bitset
    -------------------------------------------------------------
        - Standard stream output does not provide a native manipulator for binary prior to C++20/C++23.
        - std::bitset<N> (in <bitset>) prints binary representations directly:
          std::bitset<8> b{ 0b1010'0101 };
          std::cout << b << '\n'; // 10100101
        - Modern C++:
          - C++20: std::format("{:b}", 36)
          - C++23: std::println("{:b}", 36)

=================================================================
📘 C++ COMPILE-TIME PROGRAMMING & CONSTEXPR
=================================================================

    🔹 1 — WHY COMPILE-TIME PROGRAMMING
    -------------------------------------------------------------
        ✅ Enables explicit compile-time evaluation
        ✅ Compiler enforces compile-time requirement
        ✅ Benefits:
            • ⚡ Performance: faster, smaller binaries
            • 🛡️ Predictability: compiler errors if evaluation fails
            • ✅ Safety: core-language undefined behavior (signed overflow, division by zero, out-of-bounds
              access, reading an uninitialized variable) that happens during compile-time evaluation is a
              COMPILE ERROR instead of silent runtime UB (see 🔹 9)
            • 🐛 Quality: catch bugs early

    🔹 2 — CORE FEATURES IN C++
    -------------------------------------------------------------
        - constexpr variables
        - constexpr functions
        - templates
        - static_assert
        - All rely on constant expressions

    🔹 3 — CONSTANT EXPRESSIONS
    -------------------------------------------------------------
        ✅ Expression evaluatable at compile-time
        ✅ Must consist of literals, constexpr objects, const integral/enum variables with constant
           initializers, operators, and constexpr function calls
        ❌ Non-constant expressions: runtime variables or non-constexpr function calls

    🔹 4 — CONST vs CONSTEXPR VARIABLES
    -------------------------------------------------------------
        const:
            • Value cannot change after initialization
            • May be runtime or compile-time
            • ❌ Not guaranteed compile-time

        constexpr:
            • Must be compile-time constant: the initializer must be a constant expression
            • ✅ Always usable in constant expressions
            • Implicitly const

        Example:
            constexpr int x{5};   // compile-time constant
            const int y{userInput}; // runtime constant

        Rules for constexpr variables:
            • Must be initialized:   constexpr int x;   // ❌ error
            • The type must be a LITERAL TYPE (fundamental types, pointers, references, most aggregates,
              classes with a constexpr constructor). Literal types: Chapter 14, Section 15.
            • constexpr is NOT part of the type: decltype(x) is const int, and auto drops it
              (constexpr int x{5}; auto y{x}; → y is int). See Chapter 10.
            • constexpr applies to the OBJECT being declared (top-level). For pointers and references this
              matters: constexpr const int* p makes the POINTER constexpr. See Chapter 12.

    🔹 5 — WHICH CONST VARIABLES ARE USABLE IN CONSTANT EXPRESSIONS?
    -------------------------------------------------------------
        - constexpr variable                          → ✅ always
        - const INTEGRAL or ENUM variable with a
          constant-expression initializer             → ✅ yes   (const int n{5};  const Color c{blue};)
        - const variable initialized at runtime       → ❌ no    (const int n{readValue()};)
        - const variable of any other type            → ❌ no, even with a literal initializer
          (const double d{2.5};  const std::string_view sv{"hi"};) → use constexpr instead
        - Why only integral/enum: this rule predates constexpr (C++98 needed const int for array sizes).
          constexpr was added in C++11 to give every literal type the same ability.
        ⚠️ GCC accepts "int arr[n];" with a runtime n as a non-standard extension (variable length array).
           That does NOT mean n is a constant expression. Compile with -pedantic-errors to see the standard
           behavior, and use static_assert to test whether something really is a constant expression.
        ✅ Best practice: use constexpr (not const) whenever you need a compile-time constant, even for int.
           It states the intent and gives an error if the initializer is not a constant expression.

    🔹 6 — FUNCTION PARAMETERS
    -------------------------------------------------------------
        - Function parameters initialized at runtime
        - const parameter → runtime constant
        - Parameters cannot be constexpr
        - Compile-time arguments → use non-type template parameters

    🔹 7 — CONSTEXPR FUNCTIONS
    -------------------------------------------------------------
        ✅ Can be used in constant expressions
        ⚡ Evaluates at compile-time when required, otherwise runs at runtime

        Example:
            constexpr int cmax(int x, int y) {
                return (x > y) ? x : y;
            }

        Comparison:
            int max(int x, int y);          // runtime-only
            constexpr int cmax(int x, int y); // compile-time capable

        Usage:
            int m1{ max(5,6) };             // ✅ runtime
            const int m2{ max(5,6) };       // ✅ runtime (max is not constexpr, so m2 is a runtime constant)
            constexpr int m3{ max(5,6) };   // ❌ error

            int m4{ cmax(5,6) };            // ✅ runtime or compile-time (compiler's choice: not required)
            const int m5{ cmax(5,6) };      // ✅ compile-time: a const INTEGRAL variable's initializer must be
                                            //    tried at compile-time (🔹 10), so m5 is usable in constant
                                            //    expressions (static_assert(m5 == 6) compiles)
            constexpr int m6{ cmax(5,6) };  // ✅ compile-time (required)

        (Full coverage of constexpr functions, consteval and constinit: F_Constexpr_functions)

    🔹 8 — CONSTANT EXPRESSION RULES
    -------------------------------------------------------------
        ✅ Allowed:
            • Literals: 5, 1.2
            • Operators on constant expressions
            • sizeof(...), alignof(...), noexcept(...)
            • const integral/enum variables with constant initializers (rule kept from C++98)
            • constexpr variables
            • constexpr function calls (with constant arguments)
            • new / delete inside a constant evaluation, IF every allocation is freed before that
              evaluation ends (transient allocation, C++20)
            • A throw-expression that is NOT evaluated (e.g. in the branch of ?: or if that is not taken)
            • typeid expressions (on polymorphic objects since C++20). Note: comparing them needs
              std::type_info::operator==, which is constexpr only since C++23.

        ❌ Not allowed:
            • Non-const variables
            • const non-integral (e.g., const double)
            • Non-constexpr function returns
            • Function parameters, where a constant expression is REQUIRED inside the function body
              (static_assert(param), template argument, constexpr local initializer). Inside a constexpr
              function that is being evaluated at compile-time, parameters may still be passed on to other
              constexpr functions (see F_Constexpr_functions).
            • std::cout, std::cin
            • Memory allocated with new that is still allocated when the evaluation ends (non-transient)
            • EVALUATING a throw-expression (until C++26)
            • Any undefined behavior (overflow, division by zero, out-of-bounds, dangling access, ...)
            • Reading an uninitialized variable
            • reinterpret_cast, and converting a pointer to an integer
            • Reading a volatile object, or a mutable member of a constexpr object
            • Modifying an object whose lifetime did not begin inside the same constant evaluation
              (e.g. a global variable)

    🔹 9 — COMPILE-TIME UB DETECTION
    -------------------------------------------------------------
        - At runtime, UB may crash, print garbage, or appear to work.
        - During compile-time evaluation, an expression containing core-language UB is NOT a constant
          expression, so the compiler must reject it:
              constexpr int a{ INT_MAX + 1 };        // ❌ overflow in constant expression
              constexpr int b{ divide(1, 0) };       // ❌ division by zero
              constexpr int c{ elementAt(3) };       // ❌ array subscript out of bounds
              constexpr int d{ readUninitialized() };// ❌ value not usable in a constant expression
              constexpr int e{ 1 << 40 };            // ❌ shift count >= width of type
        ✅ Trick: static_assert(f(args) == expected); tests f AND proves the call has no UB.
        ⚠️ Only the compile-time call is checked. The same function called at runtime with bad arguments is
           still silent UB.
        ⚠️ Only core-language UB is guaranteed to be caught. Breaking a standard library precondition
           (e.g. std::vector::operator[] out of range) is not required to be diagnosed.

    🔹 10 — EVALUATION TIMING
    -------------------------------------------------------------
        - Constant expressions are CAPABLE of compile-time evaluation
        - Compiler required to evaluate at compile-time only when context demands
        - Categories:
            • Never → non-constant expression
            • Possibly → optimizable runtime expression
            • Likely → constant expression
            • Always → constant expression required

        Contexts where compile-time evaluation is REQUIRED ("manifestly constant-evaluated"):
            • initializer of a constexpr variable
            • static_assert condition
            • array bound, template argument, case label, enumerator value, bit-field width, alignas
            • noexcept(expr) specifier, explicit(bool), if constexpr condition
            • calls to consteval functions
        Contexts where the compiler must TRY compile-time evaluation first:
            • initializer of a const integral/enum variable (so it can be usable in constant expressions)
            • initializer of a variable with static or thread storage duration (global, static local,
              static member): if the initializer is a constant expression, the variable gets
              "constant initialization" (no runtime initialization code, no initialization-order problem)
        Everywhere else (e.g. int x{ cmax(5,6) }; as a non-const local), compile-time evaluation is only an
        optional optimization.
        - std::is_constant_evaluated() (C++20) returns true exactly in the first two groups:
              int a{ f() };           → false        const int b{ f() };     → true
              constexpr int c{ f() }; → true         static int d{ f() };    → true
              global int g{ f() };    → true         const double e{ f() };  → false

    🔹 11 — CONSTEXPR LOCAL vs STATIC CONSTEXPR LOCAL
    -------------------------------------------------------------
        - A constexpr local variable is still an AUTOMATIC (stack) object: created on every call,
          destroyed on return.
            • Its VALUE is usually folded into the code, but taking its address or indexing it with a
              runtime value needs a real object, so a large table may be rebuilt on every call.
            • Returning a pointer/reference to it → dangling pointer.
        - A static constexpr local exists once for the whole program and is initialized at compile-time
          (no runtime cost, no initialization guard). Safe to return a pointer/reference to.
            const int* lookup(int i) {
                static constexpr int table[5]{ 0, 1, 4, 9, 16 };
                return &table[i];          // OK
            }
        ✅ Prefer static constexpr for lookup tables inside functions.
        (Inside a constexpr function, a static constexpr local is allowed only since C++23.)

    🔹 12 — GLOBAL CONSTANTS IN HEADERS: LINKAGE AND inline constexpr (C++17)
    -------------------------------------------------------------
        - A const or constexpr variable at namespace scope has INTERNAL linkage.
        - Defined in a header, every .cpp that includes it gets its OWN copy:
            • legal (no ODR violation, no linker error)
            • but duplicated storage, and &g_x differs between .cpp files
        - C++17 inline constexpr makes it an inline variable: ONE object shared by all .cpp files.
              constexpr int g_internal{ 42 };       // one copy per .cpp file
              inline constexpr int g_inline{ 42 };  // one copy for the program
        ✅ Best practice (C++17+): define global constants in headers as inline constexpr,
           inside a namespace.
        - Related: static constexpr data members are implicitly inline since C++17 (Chapter 15).

    🔹 13 — const vs constexpr vs consteval vs constinit (QUICK MAP)
    -------------------------------------------------------------
        • const      → variable is read-only; value may be known at runtime only
        • constexpr  → variable: compile-time constant, implicitly const
                       function: CAN be evaluated at compile-time
        • consteval  → function MUST be evaluated at compile-time (C++20)
        • constinit  → static/thread-local variable MUST be initialized at compile-time,
                       but stays MUTABLE (C++20)
        (consteval and constinit in depth: F_Constexpr_functions)

    🔹 14 — BEST PRACTICES
    -------------------------------------------------------------
        ✅ Use constexpr whenever possible for compile-time constants
        ✅ Use const for runtime constants
        ✅ constexpr works for non-integral types (e.g., double)
        ✅ Use constexpr functions for compile-time computations
        ✅ Prefer non-type template parameters for compile-time arguments
        ✅ Prefer constexpr variables and functions over #define macros: they have a type, obey scope
           and namespaces, are visible to the debugger, and give real compile errors
        ✅ Use inline constexpr for global constants in headers (C++17)
        ✅ Use static constexpr for lookup tables inside functions

    🔹 15 — KEY INSIGHTS
    -------------------------------------------------------------
        ⚠️ const ≠ compile-time guarantee
        ✅ constexpr enforces compile-time usability
        ⚡ Compile-time evaluation requires values always known at compile-time
        🛑 Compiler errors occur if compile-time requirements not met
        🛡️ A compile-time call cannot hide undefined behavior

=================================================================
📘 C++ STRINGS: std::string & std::string_view
=================================================================

    🔹 1 — C-STYLE STRINGS
    -------------------------------------------------------------
        - "Hello, world!" (const char[])
        - C-style string variables:
            • Hard to assign new values
            • Risk of undefined behavior if sizes mismatch
        ✅ Modern C++: Prefer std::string or std::string_view

    🔹 2 — INTRODUCING std::string
    -------------------------------------------------------------
        #include <string>
        std::string str{};                  // empty string
        std::string name{"Alex"};           // initialize with literal
        name = "John";                      // assign new value

        - Numeric characters are text, not numbers:
            • std::string myID{"45"};   // "45" != 45

    🔹 3 — INPUT / OUTPUT
    -------------------------------------------------------------
        #include <iostream>
        #include <string>

        - std::cout << name << '\n';       // output string
        - std::cin >> name;                 // stops at first whitespace
        - std::getline(std::cin >> std::ws, name); // full-line input

        • std::ws: skips leading whitespace when mixing >> and getline()

    🔹 4 — STRING LENGTH
    -------------------------------------------------------------
        - name.length();                    
        - int len = static_cast<int>(name.length()); 
        - C++20: std::ssize(name) returns signed integral

    🔹 5 — DYNAMIC MEMORY & PERFORMANCE
    -------------------------------------------------------------
        - std::string allocates memory dynamically
        - Handles variable-length strings
        ❌ Copies are expensive → avoid passing by value
        ✅ Prefer std::string_view for read-only function parameters
        ✅ Returning by value is OK due to move semantics

    🔹 6 — STRING LITERALS AS std::string
    -------------------------------------------------------------
        #include <string>
        using namespace std::string_literals;

        "foo"     // C-style
        "foo"s    // std::string literal
        ⚠️ Use sparingly; convenient for type deduction

    🔹 7 — CONSTEXPR STRINGS
    -------------------------------------------------------------
        ❌ constexpr std::string variable NOT supported in C++17 or earlier
        ✅ In C++20, std::string gained transient allocation support in constexpr functions (must be freed before compile-time ends)
           (library support needed: e.g. GCC 12+ with libstdc++. g++ 11 rejects it.)
        ⚠️ A constexpr std::string VARIABLE is still not portable: the string must not own heap memory when
           compile-time evaluation ends (non-transient allocation is not allowed).
               constexpr std::string empty{};          // ✅ OK: no allocation
               constexpr std::string s{ "hello" };     // ⚠️ may compile on some implementations (short text can fit
                                                       //    in the small-string buffer), fails on others: not portable
                                                       //    (g++-14/libstdc++ accepts "hello", rejects a 52-char string)
               constexpr std::string longText{ "...text longer than the small-string buffer..." };  // ❌ heap → error
        ✅ Typical C++20 use: build/process a std::string INSIDE a constexpr function and return a size,
           a char, or a std::array; do not keep the std::string itself.
        ✅ Use std::string_view for compile-time string constants

    🔹 8 — BEST PRACTICES
    -------------------------------------------------------------
        ✅ Prefer std::string over C-style strings
        ✅ Use std::getline(std::cin >> std::ws, var) for full-line input
        ✅ Avoid passing std::string by value; use std::string_view
        ✅ Use move semantics when returning local std::string
        ✅ Use "s" suffix for std::string literals if needed
        • Length functions:
            - .length() → size_t
            - std::ssize() → signed type

    🔹 9 — EXAMPLES
    -------------------------------------------------------------
        #include <iostream>
        #include <string>
        using namespace std::string_literals;

        int main() {
            std::string name{"Alex"};
            std::cout << "My name is: " << name << '\n';

            name = "Jason";
            std::cout << "Now: " << name << '\n';

            std::string fullName{};
            std::cout << "Enter full name: ";
            std::getline(std::cin >> std::ws, fullName);

            std::cout << fullName << " has "
                      << name.length() << " characters\n";

            std::string strLiteral = "Hello"s; // std::string literal
        }

=================================================================
📘 C++ STRINGS: std::string_view
=================================================================

    🔹 1 — PROBLEM WITH std::string
    -------------------------------------------------------------
        ❌ Copying std::string is expensive
        - Initializing std::string copies initializer
        - Passing by value → another copy

        Example:
            #include <string>
            std::string s{"Hello, world!"};
            std::cout << s << '\n';

            void printString(std::string str) { std::cout << str << '\n'; }
            printString(s); // 2 copies total

    🔹 2 — INTRODUCING std::string_view (C++17)
    -------------------------------------------------------------
        ✅ Read-only access without copying
        ✅ Can view C-style strings, std::string, or another std::string_view

        Example:
            #include <string_view>
            void printSV(std::string_view str) { std::cout << str << '\n'; }

            std::string_view s{"Hello, world!"};
            printSV(s); // no copies

    🔹 3 — FLEXIBLE INITIALIZATION
    -------------------------------------------------------------
        - Initialize from:
            • C-style string: std::string_view s1{"Hello"};
            • std::string: std::string_view s2{s};
            • std::string_view: std::string_view s3{s2};

        - Function parameters accept:
            printSV("Hello"); // C-style
            printSV(s);       // std::string
            printSV(s2);      // std::string_view

    🔹 4 — std::string_view → std::string
    -------------------------------------------------------------
        ❌ Implicit conversion NOT allowed
        ✅ Explicit conversion:
            std::string s{sv};
            printString(static_cast<std::string>(sv));

    🔹 5 — ASSIGNMENT
    -------------------------------------------------------------
        - Reassigning changes view, not original string

            std::string name{"Alex"};
            std::string_view sv{name};
            sv = "John";        // views "John"
            std::cout << name;  // prints "Alex"

    🔹 6 — LITERALS
    -------------------------------------------------------------
        - C-style: "foo"
        - std::string: "foo"s
        - std::string_view: "foo"sv

        using namespace std::string_literals;
        using namespace std::string_view_literals;

        std::cout << "foo\n";
        std::cout << "goo\n"s;
        std::cout << "moo\n"sv;

    🔹 7 — CONSTEXPR std::string_view
    -------------------------------------------------------------
        ✅ Fully supported → preferred for symbolic constants
        constexpr std::string_view s{"Hello, world!"};
        std::cout << s << '\n';

=================================================================
📘 C++ STRINGS: std::string vs std::string_view (Concise Notes)
=================================================================

    🔹 1 — OWNERS AND VIEWERS ANALOGY
    -------------------------------------------------------------
        ✅ std::string = owner
            - Makes a copy of initializer → independent
            - Responsible for memory management
            - Example:
                  std::string s{"Hello"}; // s owns the string

        ✅ std::string_view = viewer
            - Read-only access, no copy → cheap
            - Depends on the original string
            - Example:
                  std::string_view sv{s}; // sv views s

        ⚠️ Key insight:
            - Owners manage data; viewers just observe
            - Dangling view if original string destroyed

    🔹 2 — std::string: EXPENSIVE COPY
    -------------------------------------------------------------
        Example: passing by value creates copies

            void printString(std::string str) {
                std::cout << str << '\n';
            }

            std::string s{"Hello"};
            printString(s); // ✅ copies s → expensive

        💡 Tip: Use only when ownership or modification is required

    🔹 3 — std::string_view: SAFE AND LIGHTWEIGHT
    -------------------------------------------------------------
        - Read-only access without copying
        - Can view C-style strings, std::string, or another std::string_view
        - Must ensure viewed string outlives the view

        Example: function parameter
            void printSV(std::string_view str) {
                std::cout << str << '\n';
            }

            printSV("Hello");  // ✅ C-style string
            printSV(s);        // ✅ std::string
            printSV(sv);       // ✅ std::string_view

        ⚠️ Warning:
            - Dangling view occurs if original string is destroyed or modified
            - ❌ Do NOT initialize with temporary std::string

    🔹 4 — IMPROPER USE CASES
    -------------------------------------------------------------
        ❌ Viewing destroyed local string
            { std::string s{"Hello"}; sv = s; } // s destroyed → sv dangling

        ❌ Viewing temporary return value
            std::string_view name{ getName() }; // dangling

        ❌ Viewing std::string literal via "s" suffix
            std::string_view name{"Alex"s}; // dangling

        ❌ Modifying string invalidates views
            s = "New"; // sv now invalid

        ✅ Revalidating invalid view:
            sv = s; // now sv valid again

    🔹 5 — RETURNING std::string_view
    -------------------------------------------------------------
        ✅ Safe:
            - Return C-style string literals
            - Return std::string_view parameter (exists in caller scope)

        ⚠️ Warning:
            - Return view of local variable → dangling
            - Temporary objects must be used immediately

    🔹 6 — VIEW MODIFICATION FUNCTIONS
    -------------------------------------------------------------
        - remove_prefix(n): removes n chars from left
        - remove_suffix(n): removes n chars from right

        Example:
            std::string_view str{"Peach"};
            str.remove_prefix(1); // "each"
            str.remove_suffix(2); // "ea"
            str = "Peach";        // reset view

    🔹 7 — SUBSTRINGS AND NULL-TERMINATION
    -------------------------------------------------------------
        - Can view substrings without copying
        - May or may not be null-terminated
        - Length is tracked internally via an internal pointer and length member
        ⚠️ CRITICAL WARNING: Do not assume std::string_view is null-terminated!
            - Calling sv.data() on a substring or sliced view and passing it to C-style functions
              expecting null-terminated strings (strlen, printf("%s"), std::atoi, fopen) causes buffer overrun!
            - If a null-terminated string is required, convert explicitly: std::string{sv}

    🔹 8 — QUICK GUIDE: WHEN TO USE std::string vs std::string_view
    -------------------------------------------------------------
        Variables:
            std::string ✅ → modify, store user input, store return value
            std::string_view ✅ → read-only view, symbolic constant, non-dangling return value

        Function parameters:
            std::string ❌ → rare: needs modification or C++14 compatibility
            std::string_view ✅ → read-only, works with non-null-terminated strings

        Return types:
            std::string ✅ → local variable, function call returning std::string
            std::string_view ✅ → C-style string literal, view parameter

    🔹 9 — KEY INSIGHTS
    -------------------------------------------------------------
        std::string:
            - Expensive to copy → avoid by-value passing
            - Modifying invalidates views
            - Safe to return local variable by value

        std::string_view:
            - Lightweight, read-only
            - Can view string literals or existing strings
            - Dangling views = undefined behavior
            - May or may not be null-terminated
