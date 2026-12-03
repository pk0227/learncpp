1. Constexpr functions
    -- constexpr keyword : used to create compile-time (symbolic) constants.
    -- constant expressions : expressions that can be evaluated at compile-time rather than runtime.

    challenge with constant expressions 
        -- is that function call to a normal function are not allowed in constant expressions.

    -- Constexpr functions can be used in constant expressions.
    -- If a required constant expression contains a constexpr function call, that constexpr function call must evaluate at compile-time.
    -- When a function call is evaluated at compile-time, the compiler will calculate the return value of the function call at compile-time, and then replace the function call with the return value.

    To evaluate at compile-time, other things must also be true:
        -- The call to the constexpr function must have arguments that are known at compile time (e.g. are constant expressions).
        -- All statements and expressions within the constexpr function must be evaluatable at compile-time.
        -- When a constexpr (or consteval) function is being evaluated at compile-time, any other functions it calls are required to be evaluated at compile-time (otherwise the initial function would not be able to return a result at compile-time).

    -- Constexpr functions can also be evaluated at runtime. In such cases, it evaluates just like a normal (non-constexpr) function.

    Constexpr/consteval function parameters are not constexpr
        -- A constexpr function parameter would imply the function could only be called with a constexpr argument. 
           But this is not the case -- constexpr functions can be called with non-constexpr arguments when the function is evaluated at runtime.
        -- Because such parameters are not constexpr, they cannot be used in constant expressions within the function.
        -- The parameters of constexpr functions may be declared as const, in which case they are treated as runtime constants.

    Constexpr functions are implicitly inline
        -- The compiler must be able to see the full definition of a constexpr (or consteval) function, not just a forward declaration.
           (Within one file, a forward declaration is fine as long as the definition appears BEFORE the first call that must be
            evaluated at compile-time. A compile-time call before the definition fails: "used before its definition".)
        -- Constexpr/consteval functions used in multiple source files should be defined in a header file so they can be included into each source file.
        -- For constexpr function calls that are only evaluated at runtime, a forward declaration is sufficient to satisfy the compiler. This means you can use a forward declaration to call a constexpr function defined in another translation unit, 
           but only if you invoke it in a context that does not require compile-time evaluation.
        -- ⚠️ Correction: the forward declaration satisfies the COMPILER only. Because constexpr functions are implicitly inline,
           the standard requires them to be DEFINED in every translation unit that uses them, so the program above is ill-formed.
           In practice GCC warns "inline function 'constexpr int twice(int)' used but never defined", and linking fails with
           "undefined reference" whenever the defining file does not happen to emit an out-of-line copy (always at -O2, and at -O0
           if the defining file never calls the function itself). Always define constexpr/consteval functions in a header.
    Recap
        -- Marking a function as constexpr means it can be used in a constant expression. It does not mean “will evaluate at compile-time”.
        -- A constant expression (which may contain constexpr function calls) is only required to evaluate at compile-time in contexts where a constant expression is required.
        -- In contexts that do not require a constant expression, the compiler may choose whether to evaluate a constant expression (which may contain constexpr function calls) at compile-time or at runtime.
        -- A runtime (non-constant) expression (which may contain constexpr function calls or non-constexpr function calls) will evaluate at runtime.
           (The full list of contexts that require compile-time evaluation: Chapter 5, 🔹 10 — EVALUATION TIMING.)
    -- Note that even non-constexpr functions could be evaluated at compile-time under the as-if rule.

    Key insight
    -- Put another way, we can categorize the likelihood that a function will actually be evaluated at compile-time as follows:

    Always (required by the standard):
    -- Constexpr function is called where constant expression is required.
    -- Constexpr function is called from other function being evaluated at compile-time.

    Probably (there’s little reason not to):
    -- Constexpr function is called where constant expression isn’t required, all arguments are constant expressions.

    Possibly (if optimized under the as-if rule):
    -- Constexpr function is called where constant expression isn’t required, some arguments are not constant expressions but their values are known at compile-time.
    -- Non-constexpr function capable of being evaluated at compile-time, all arguments are constant expressions.

    Never (not possible):
    -- Constexpr function is called where constant expression isn’t required, some arguments have values that are not known at compile-time.    

2. Forcing a constexpr function to be evaluated at compile-time (Consteval)
    Consteval
        -- C++20 introduces the keyword consteval, which is used to indicate that a function must evaluate at compile-time, otherwise a compile error will result. Such functions are called immediate functions.

        if std::is_constant_evaluated() / if consteval
            -- In cases where the compiler is required to evaluate a constant expression at compile-time std::is_constant_evaluated() will true.
               (It is also true during the TRIAL compile-time evaluation of a const integral variable's initializer and of a
                static/global variable's initializer: see Chapter 5, 🔹 10.)
            -- However, sometimes the compiler may also be required to evaluate a non-constant expression at compile-time. In such cases, std::is_constant_evaluated() will return false even though the function did evaluate at compile-time.
               ⚠️ Correction: "required" should read "may choose": when the context does not require a constant expression, the
               optimizer may still fold the call at compile-time (as-if rule). std::is_constant_evaluated() then returns false,
               and the folded result is the one the runtime (false) branch would produce.
            -- So std::is_constant_evaluated() really means “the compiler is being forced to evaluate this at compile-time”, not “this is evaluating at compile-time”.
            -- Introduced in C++23, if consteval is a replacement for if (std::is_constant_evaluated()) that provides a nicer syntax and fixes some other issues. 
               The issues it fixes:
                   1. if constexpr (std::is_constant_evaluated()) is ALWAYS true (the condition of if constexpr is itself a
                      required constant expression), so its runtime branch is dead code. GCC warns "always evaluates to true".
                      if consteval has no condition, so this mistake cannot be written.
                   2. Inside if (std::is_constant_evaluated()) { ... }, a consteval function cannot be called with the function's
                      own parameters ("'n' is not a constant expression"). The first branch of if consteval is an
                      "immediate function context", so consteval calls with parameters are allowed there.
               (if consteval needs GCC 12+ / Clang 14+. g++ 11 does not support it: use the feature-test macro
                __cpp_if_consteval to choose, as in 10_if_consteval_and_is_constant_evaluated.cpp.)
            -- Trial evaluation surprise:
                   int y{ 0 };
                   const int a{ std::is_constant_evaluated() ? y : 1 };   // a == 1 !
               The compiler first tries the initializer at compile-time with true: it reads y, which is not a constant
               expression, so the trial fails. It then initializes a at runtime with false, which picks 1.
        -- The downside of consteval functions is that such functions can’t evaluate at runtime, making them less flexible than constexpr functions, which can do either.
        -- it would still be useful to have a convenient way to force constexpr functions to evaluate at compile-time (even when the return value is being used where a constant expression is not required), 
           so that we can explicitly force compile-time evaluation when possible, and runtime evaluation when we can’t.
           The technique: pass the call through a consteval helper. Its argument must be a constant expression, so the inner
           constexpr call is forced to evaluate at compile-time:
               consteval auto forceCompileTime(auto value) { return value; }   // C++20 abbreviated function template
               std::cout << forceCompileTime(compare(5, 6));                  // compare(5, 6) runs at compile-time
    -- Constexpr/consteval functions can use non-const local variables.

    Constexpr/consteval functions can use function parameters and local variables as arguments in constexpr function calls
        -- When a constexpr (or consteval) function is being evaluated at compile-time, any other functions it calls are required to be evaluated at compile-time.
        -- Perhaps surprisingly, a constexpr or consteval function can use its function parameters (which aren’t constexpr) or even local variables (which may not be const at all) as arguments in a constexpr function call. 
           When a constexpr or consteval function is being evaluated at compile-time, the value of all function parameters and local variables must be known to the compiler (otherwise it couldn’t evaluate them at compile-time). 
           Therefore, in this specific context, C++ allows these values to be used as arguments in a call to a constexpr function, and that constexpr function call can still be evaluated at compile-time. 

    Can a constexpr function call a non-constexpr function?
        -- The answer is yes, but only when the constexpr function is being evaluated in a non-constant context. A non-constexpr function may not be called when a constexpr function is evaluating in a constant context 
           (because then the constexpr function wouldn’t be able to produce a compile-time constant value), and doing so will produce a compilation error.    
        -- Before C++23, a constexpr function for which NO argument values could ever produce a constant expression was ill-formed
           (no diagnostic required). So "constexpr int foo(int x) { return getValue(x); }" with a non-constexpr getValue() was
           not allowed, and examples add a path such as "if (x < 0) return 0;" that avoids the non-constexpr call.
           C++23 (P2448R2) removed that rule (GCC 13+). It also allows non-literal parameter and return types.
        -- Avoid calling non-constexpr functions from within a constexpr function if possible.
        -- If your constexpr function requires different behavior for constant and non-constant contexts, conditionalize the behavior with if (std::is_constant_evaluated()) (in C++20) or if consteval (C++23 onward).
        -- Always test your constexpr functions in a constant context, as they may work when called in a non-constant context but fail in a constant context.        
    Consteval rules
        -- Every call must produce a constant expression. consteval functions are implicitly inline.
        -- A constexpr function may call a consteval function with constant arguments (e.g. literals), but not with its own
           parameters ("'b' is not a constant expression").
           C++23 P2564R3 ("consteval needs to propagate up", a defect report against C++20, GCC 14+) relaxes this ONLY for
           TEMPLATED constexpr functions, lambdas, and defaulted special members: those silently become immediate functions
           themselves, so they compile but can then only be called at compile-time. A plain (non-template) constexpr function
           still gets the error (verified with g++-14 -std=c++23).
        -- The address of a consteval function may only be taken inside another immediate function context; a pointer to it
           must never reach runtime code ("taking address of an immediate function").
        -- A consteval virtual function may only be overridden by consteval functions (and vice versa).
        -- consteval and constexpr cannot be combined on one function.
    When should I constexpr a function?
        -- As a general rule, if a function can be evaluated as part of a required constant expression, it should be made constexpr.

        A pure function is a function that meets the following criteria:
            -- The function always returns the same return result when given the same arguments
            -- The function has no side effects (e.g. it doesn’t change the value of static local or global variables, doesn’t do input or output, etc…).

        -- Pure functions should generally be made constexpr.

        -- Constexpr functions don’t always need to be pure. In C++23, constexpr functions can use and modify static local variables.
           Since the value of a static local persists across function calls, modifying a static local variable is considered a side-effect.
           ⚠️ Correction: in C++23 a constexpr function may DECLARE a static (or thread_local) local variable, but a compile-time
           evaluation that reaches that declaration fails. So the static local can only be used and modified when the function
           runs at RUNTIME. The one exception: a static constexpr local (C++23, P2647) is usable during compile-time evaluation,
           because it can never be modified. (g++ 11 rejects both; GCC 13+ supports them.)
    Why not constexpr every function?
        There are a few reasons you may not want to constexpr a function:
            -- constexpr signals that a function can be used in a constant expression. If your function cannot be evaluated as part of a constant expression, it should not be marked as constexpr.
            -- constexpr is part of the interface of a function. Once a function is made constexpr, it can be called by other constexpr functions or used in contexts that require constant expressions. Removing the constexpr later will break such code.
            -- constexpr functions can be harder to debug since you can’t breakpoint or step through them in a debugger.
            -- Compile-time work costs build time: a heavy constexpr computation runs in every build of every file that triggers it.
3. Constinit and compile-time variable initialization (C++20)
    constinit
        -- C++20 introduces the constinit keyword.
        -- constinit asserts that a variable with static storage duration (global variables, static member variables, static local variables)
           or thread storage duration is initialized at compile-time with a constant initializer.
        -- Key distinction from constexpr:
           -- constexpr implies const: a constexpr variable is immutable.
           -- constinit does NOT imply const: a constinit variable can be modified at runtime!
        -- Primary purpose: Prevents the Static Initialization Order Fiasco (SIOF) by guaranteeing that static/global variables
           are fully initialized during the constant static initialization phase before any dynamic initialization runs.
           Precisely: it guarantees that THIS variable is ready before any dynamic initializer runs, so dynamic initializers
           in other files can safely read it. It cannot help a variable that genuinely needs runtime initialization (that
           variable simply fails to compile with constinit), and it does not change destruction order at program exit.
    constinit rules
        -- Only for variables with static or thread storage duration. "constinit int x{1};" as an ordinary local is an error.
        -- Without constinit, a static variable whose initializer is not a constant expression silently falls back to runtime
           initialization. With constinit, that is a compile error ("does not have a constant initializer").
        -- Because a constinit variable may change at runtime, its value is NOT usable in constant expressions
           (constinit int a{1}; constinit int b{a}; → error).
        -- constinit and constexpr cannot be combined (constexpr already guarantees constant initialization).
           constinit const is allowed: compile-time initialized and read-only.
        -- constinit may also be written on an extern declaration (extern constinit int g;). Other files then know the variable
           needs no runtime initialization, so the compiler can skip initialization checks. This matters most for
           thread_local variables, whose access otherwise goes through a hidden initialization check.
        -- The type may have a non-trivial destructor: constinit only covers initialization. The object is still destroyed at
           program exit.
4. Evolution of constexpr across C++ Standards
    -- C++11:
       -- Very restrictive: constexpr functions could only contain a single return statement, using recursion and ternary operators.
       -- No local variables, loops, or multiple statements allowed.
       -- constexpr non-static member functions were implicitly const. void return type not allowed.
    -- C++14:
       -- Substantially relaxed: loops (for, while), branches (if, switch), and mutable local variables allowed inside constexpr functions.
       -- Void-returning constexpr functions permitted.
       -- constexpr member functions are no longer implicitly const, and may modify members of objects created during the evaluation.
    -- C++17:
       -- Lambdas are implicitly constexpr when possible; constexpr lambdas (section 6).
       -- if constexpr (section 5).
       -- static constexpr data members are implicitly inline; inline constexpr variables (Chapter 5, 🔹 12).
       -- More of the standard library became constexpr (e.g. std::array non-const access, std::string_view, std::char_traits).
    -- C++20:
       -- consteval keyword: immediate functions that must evaluate at compile-time.
       -- constinit keyword: guarantees compile-time initialization for static/thread-local storage without requiring const.
       -- std::is_constant_evaluated() in <type_traits>.
       -- Transient dynamic allocations permitted (constexpr std::vector and std::string allowed, as long as freed before compile-time finishes).
          (library support: GCC 12+; g++ 11 supports only raw new/delete, see section 8.)
       -- Virtual constexpr functions and dynamic_cast allowed.
       -- try/catch blocks allowed if no exception is actually thrown during constant evaluation.
       -- Uninitialized local variables allowed (they must be assigned before being read).
       -- Changing the active member of a union; constexpr destructors (Chapter 15); typeid on polymorphic objects;
          asm declarations (if not evaluated); most of <algorithm> and <numeric> (std::sort, std::accumulate, ...).
    -- C++23:
       -- if consteval introduced as cleaner, less error-prone replacement for if (std::is_constant_evaluated()).
       -- static local variables and thread_local variables allowed in constexpr functions (when unreached during constant evaluation).
       -- Non-literal variables allowed in branches that are not evaluated at compile-time.
       -- goto and labels allowed (when not evaluated at compile-time).
       -- static constexpr locals usable during compile-time evaluation (P2647).
       -- No requirement that some argument values produce a constant expression; non-literal parameter/return types (P2448).
       -- consteval propagation (P2564, also a C++20 defect report): constexpr function TEMPLATES, lambdas, and defaulted
          special members that call consteval functions with non-constant arguments become immediate functions.
       -- More library: std::unique_ptr, std::type_info::operator==, some <cmath> functions (std::abs, std::fmin, ...).
       (g++ 11 implements none of the C++23 core-language items above; all of them verified on g++-14 -std=c++23.)
    -- C++26 (status checked with g++-14 -std=c++26):
       -- Casting from void* to the original type in constant evaluation (P2738)        → works on GCC 14
       -- static_assert with computed messages (P2741)                                  → works on GCC 14
       -- Throwing AND catching exceptions during constant evaluation (P3068)           → not yet in GCC 14
       -- constexpr placement new (P2747)                                               → not yet in GCC 14
       -- constexpr structured bindings (P2686): "constexpr auto [a, b]{ f() };"        → not yet in GCC 14
       -- More <cmath> functions constexpr.
    What a constexpr function may contain (quick table; examples in 13_constexpr_function_body_rules.cpp)
        +-----------------------------------------------+--------------------+
        | Feature                                       | Allowed since      |
        +-----------------------------------------------+--------------------+
        | single return statement, recursion, ?:        | C++11              |
        | local variables, loops, if/switch, void       | C++14              |
        | modify objects created during evaluation      | C++14              |
        | uninitialized locals, try/catch, asm          | C++20              |
        | virtual, dynamic_cast, typeid, union switch   | C++20              |
        | transient new/delete                          | C++20              |
        | goto, static/thread_local, non-literal vars   | C++23 (if not      |
        |                                               | evaluated)         |
        | coroutines                                    | never              |
        +-----------------------------------------------+--------------------+
5. if constexpr (C++17)
    -- if constexpr (condition) chooses a branch at compile-time. The condition must be a constant expression.
    -- Inside a template, the branch that is not taken (the "discarded statement") is NOT instantiated. Its code only has to be
       valid for the types that actually take it, so each branch can use operations that only some types support:
           template <typename T>
           std::string describe(const T& value)
           {
               if constexpr (std::is_integral_v<T>) return "integer " + std::to_string(value);
               else                                 return "text " + std::string{ value };
           }
       With a plain if, describe(std::string{...}) would not compile: both branches would be instantiated.
    -- Branches may deduce different return types (auto), because only one branch exists per instantiation.
    -- Outside a template, both branches are still fully checked (names must exist, types must match). Only the generated
       code is dropped.
    -- if constexpr (std::is_constant_evaluated()) is a bug: always true (see section 2).
    -- if constexpr vs if consteval:
           if constexpr (cond) → picks a branch from a constant CONDITION (C++17)
           if consteval        → picks a branch from WHERE the function is being evaluated (C++23)
6. Constexpr and consteval lambdas
    -- Since C++17, a lambda's call operator is implicitly constexpr whenever it meets the constexpr function requirements.
       (In C++14, lambdas could never be used in constant expressions.)
           auto square{ [](int x) { return x * x; } };
           static_assert(square(4) == 16);
           std::array<int, square(3)> arr{};     // usable as a template argument
    -- Writing constexpr after the parameter list documents the intent: [](int x) constexpr { ... }. If the body could never be
       constant-evaluated, the program is ill-formed (GCC reports it only when the lambda is used in a constant expression).
    -- Captured variables are usable at compile-time if their values are constant expressions.
    -- C++20: consteval after the parameter list makes every call compile-time only: [](int x) consteval { return 2 * x; }.
    -- Constexpr lambdas also run at runtime with runtime arguments, like constexpr functions.
7. Compile-time validation with throw
    -- A throw-expression may appear in a constexpr function. If it is not evaluated, the call can still be a constant expression.
    -- If it IS evaluated during compile-time evaluation, the call is not a constant expression, so the compiler reports an error.
       At runtime, the same function throws a normal exception:
           constexpr int checkedPercent(int v)
           {
               if (v < 0 || v > 100) throw std::out_of_range{ "percent must be in [0, 100]" };
               return v;
           }
           constexpr int ok{ checkedPercent(80) };     // fine
           constexpr int bad{ checkedPercent(150) };   // compile ERROR
           checkedPercent(userInput);                  // runtime: throws std::out_of_range
    -- One function therefore gives a compile error for bad constants and an exception for bad runtime input.
    -- (C++26 allows exceptions to be thrown and caught during constant evaluation, P3068.)
8. Dynamic allocation during constant evaluation (transient allocation, C++20)
    -- new/delete (and std::allocator) may be used during a constant evaluation, if every allocation is freed before that
       evaluation ends ("transient" allocation).
           constexpr int sumOfSquares(int n)
           {
               int* data{ new int[n] };
               /* fill and sum */
               delete[] data;            // freed in the same evaluation → OK
               return sum;
           }
    -- Memory still allocated when the evaluation ends is an error ("allocated storage has not been deallocated"), and so is
       keeping a pointer to it: constexpr int* p{ new int{1} }; (non-transient allocation). Compile-time heap memory cannot
       survive into the running program.
    -- This is what makes std::vector and std::string usable INSIDE constexpr functions (C++20, GCC 12+ libstdc++), but a
       constexpr std::vector VARIABLE is still impossible. Pattern: compute with a temporary std::vector, then copy the result
       into a std::array, which owns no heap memory, to keep it as a constexpr variable.
9. Compiler limits and compile-time lookup tables
    -- Compilers cap constant evaluation so that a bad constexpr call cannot hang the build. Hitting a cap is a compile error.
       GCC defaults (g++ 11):
           -fconstexpr-depth=512          maximum recursion depth
           -fconstexpr-loop-limit=262144  maximum iterations of one loop
           -fconstexpr-ops-limit=33554432 maximum operations in one evaluation
       Clang: -fconstexpr-depth, -fconstexpr-steps. MSVC: /constexpr:depth, /constexpr:steps.
    -- A common use of constexpr functions: build a lookup table at compile-time, so the program only contains the finished data.
           template <std::size_t N>
           constexpr std::array<unsigned long long, N> makeFactorialTable() { /* loop */ }
           constexpr auto factorials{ makeFactorialTable<21>() };   // 20! is the largest that fits in 64 bits
10. Portability: <cmath> and constexpr
    -- Up to C++23, std::sqrt, std::pow, std::sin, ... are NOT constexpr. (C++23 P0533 made only simple ones constexpr, such as
       std::abs, std::fmin, std::floor; C++26 extends this.)
    -- GCC treats many math functions as built-ins and folds them anyway, so constexpr double r{ std::sqrt(2.0) }; compiles on
       GCC, even with -pedantic-errors. Clang and MSVC reject it.
    -- Portable fix: write the computation as your own constexpr function (e.g. Newton's method for square roots).
