# Chapter F: Constexpr and Consteval Functions

The `constexpr` and `consteval` language features allow developers to shift computational workloads from runtime to compile-time, delivering zero-cost abstractions, guaranteed constant expressions, and enhanced type safety.

> [!NOTE]
> `constexpr` **variables**, constant expressions, and the full list of contexts that require compile-time evaluation are covered in [Chapter 5, Section 2](../5_Constants_and_Strings/Readme.md#2--compile-time-programming-and-constexpr). Constexpr **classes** are covered in [Chapter 14, Section 15](../14_Introduction_to_classes/Readme.md#15-constexpr-aggregates-and-classes).

---

### Table of Contents
1. [Constexpr Functions](#1--constexpr-functions)
2. [Forcing a Constexpr Function to Evaluate at Compile-Time (Consteval)](#2--forcing-a-constexpr-function-to-evaluate-at-compile-time-consteval)
3. [Constinit and Compile-Time Variable Initialization (C++20)](#3--constinit-and-compile-time-variable-initialization-c20)
4. [Evolution of Constexpr Across C++ Standards](#4--evolution-of-constexpr-across-c-standards)
5. [`if constexpr` (C++17)](#5--if-constexpr-c17)
6. [Constexpr and Consteval Lambdas](#6--constexpr-and-consteval-lambdas)
7. [Compile-Time Validation with `throw`](#7--compile-time-validation-with-throw)
8. [Dynamic Allocation During Constant Evaluation (Transient Allocation, C++20)](#8--dynamic-allocation-during-constant-evaluation-transient-allocation-c20)
9. [Compiler Limits and Compile-Time Lookup Tables](#9--compiler-limits-and-compile-time-lookup-tables)
10. [Portability: `<cmath>` and Constexpr](#10--portability-cmath-and-constexpr)

---

## 1 — Constexpr Functions

### The `constexpr` Keyword and Constant Expressions
- The **`constexpr`** keyword is used to create compile-time (symbolic) constants.
- **Constant expressions** are expressions that can be fully evaluated at compile-time by the compiler rather than deferred to runtime.

### Challenge with Constant Expressions
The primary challenge with constant expressions is that function calls to normal (non-constexpr) functions are **not allowed** inside constant expressions:
```cpp
int getValue() { return 5; }

int main() {
    constexpr int x = getValue(); // COMPILE ERROR: getValue() cannot be called in constant expression
}
```

### Constexpr Functions
A **constexpr function** is a function that can be used inside constant expressions:
- If a required constant expression contains a constexpr function call, that constexpr function call **must evaluate at compile-time**.
- When a function call is evaluated at compile-time, the compiler calculates the return value of the function call during compilation and replaces the function call with the resulting constant literal.

#### Mandatory Conditions for Compile-Time Evaluation
To evaluate at compile-time, the following conditions must all be satisfied:
1. The call to the constexpr function must have arguments that are known at compile-time (i.e. are constant expressions).
2. All statements and expressions within the constexpr function must be evaluatable at compile-time.
3. When a constexpr (or consteval) function is being evaluated at compile-time, any other functions it calls are required to be evaluated at compile-time (otherwise the initial function would not be able to return a result at compile-time).

```cpp
constexpr int add(int x, int y) {
    return x + y;
}

int main() {
    constexpr int sum = add(5, 6); // Evaluated at compile-time! Replaced with 11.
}
```

> [!NOTE]
> Constexpr functions can also be evaluated at **runtime**. In such cases (when invoked with non-constant arguments or in runtime contexts), the function behaves and executes just like a normal function.

### Constexpr/Consteval Function Parameters are NOT Constexpr
A common beginner misconception is assuming function parameters of a constexpr function are themselves `constexpr`.
- A `constexpr` function parameter would imply that the function could only ever be called with constant arguments. But this is not the case: constexpr functions can be called with runtime arguments.
- Because parameters are **not constexpr**, they **cannot be used in constant expressions within the function** (e.g. to initialize a `constexpr` local variable or specify an array size).
- The parameters of constexpr functions may be declared as `const`, in which case they are treated as standard runtime constants.

```cpp
constexpr int process(int val) {
    // constexpr int v2 = val; // COMPILE ERROR: 'val' is not a constant expression!
    const int v2 = val;        // OK: standard runtime const
    return v2 * 2;
}
```

### Constexpr Functions are Implicitly Inline
- The compiler must be able to see the **full definition** of a constexpr (or consteval) function at the point of invocation, not just a forward declaration.
  - Within one file, a forward declaration is fine as long as the definition appears **before** the first call that must be evaluated at compile-time. A compile-time call before the definition fails: *"used before its definition"*.
- For this reason, constexpr functions are **implicitly inline**.
- Constexpr/consteval functions used in multiple source files should be defined in **header files** so their definitions can be included directly into each translation unit.
- For constexpr function calls that are only evaluated at runtime, a forward declaration is sufficient to satisfy the compiler. This means you can use a forward declaration to call a constexpr function defined in another translation unit, but **only if** you invoke it in a context that does not require compile-time evaluation.

> [!WARNING]
> **Correction:** the forward declaration satisfies the **compiler** only. Because constexpr functions are implicitly inline, the standard requires them to be **defined in every translation unit that uses them**, so this is ill-formed. In practice GCC warns *"inline function 'constexpr int twice(int)' used but never defined"*, and linking fails with *"undefined reference"* whenever the defining file does not happen to emit an out-of-line copy (always at `-O2`, and at `-O0` if the defining file never calls the function itself). Always define constexpr/consteval functions in a header.

### Recap
- Marking a function as `constexpr` means it **can** be used in a constant expression. It does **not** mean it *will* evaluate at compile-time in all contexts.
- A constant expression (which may contain constexpr function calls) is only required to evaluate at compile-time in contexts where a constant expression is **required** (e.g. `constexpr` variable initializers, template arguments, fixed array lengths). The full list: [Chapter 5, Evaluation Timing](../5_Constants_and_Strings/Readme.md#evaluation-timing).
- In contexts that do not require a constant expression, the compiler may choose whether to evaluate a constant expression at compile-time or runtime.
- A runtime (non-constant) expression will evaluate at runtime.
- Even non-constexpr functions could theoretically be evaluated at compile-time by the compiler under the **as-if rule** as an optimization.

### Key Insight: Spectrum of Evaluation Likelihood
We can categorize the likelihood that a function will actually be evaluated at compile-time as follows:

| Likelihood | Scenario |
|---|---|
| **Always** *(required by C++ standard)* | • Constexpr function is called where a constant expression is required.<br>• Constexpr function is called from another function currently being evaluated at compile-time. |
| **Probably** *(compiler optimization)* | • Constexpr function is called where a constant expression isn’t required, but all arguments are constant expressions. |
| **Possibly** *(under as-if rule)* | • Constexpr function is called where constant expression isn’t required, some arguments are not constant expressions but their values are known at compile-time.<br>• Non-constexpr function capable of compile-time evaluation with constant arguments. |
| **Never** *(impossible)* | • Constexpr function is called where a constant expression isn’t required, and some arguments have values that are not known at compile-time. |

### 📁 Code Examples for Section 1
- [`1_constexpr_function_compile_time.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/1_constexpr_function_compile_time.cpp): Demonstrates mandatory compile-time evaluation of constexpr functions used in required constant expressions.
- [`2_constexpr_function_run_time.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/2_constexpr_function_run_time.cpp): Demonstrates runtime evaluation of a constexpr function called with non-constant runtime arguments.
- [`3_constexpr_function_any_time.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/3_constexpr_function_any_time.cpp): Demonstrates calling a constexpr function in contexts where compile-time evaluation is optional.
- [`4_constexpr_calls_non_constexpr.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/4_constexpr_calls_non_constexpr.cpp): Demonstrates that calling non-constexpr functions from a constexpr function compiles for runtime calls but fails in compile-time contexts, and why a non-constexpr-free path was needed before C++23 (P2448R2).
- [`5_constexpr_func_params_not_constexpr.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/5_constexpr_func_params_not_constexpr.cpp): Demonstrates why function parameters of constexpr functions are not constexpr and cannot initialize constexpr variables or be passed to consteval functions (still an error with P2564, which only affects templates and lambdas).
- [`6_compile_time_evaluation_scenarios.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/6_compile_time_evaluation_scenarios.cpp): Demonstrates the four categories of compile-time evaluation likelihood in practice.
- [`21_constexpr_functions_across_files/`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/21_constexpr_functions_across_files/main.cpp) ([`constexpr_math.h`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/21_constexpr_functions_across_files/constexpr_math.h), [`other.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/21_constexpr_functions_across_files/other.cpp), [`main.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/21_constexpr_functions_across_files/main.cpp)): Sharing a constexpr function across two `.cpp` files by defining it in a header; the comments show the forward-declaration version and why it fails to link. Build both files together.

---

## 2 — Forcing a Constexpr Function to Evaluate at Compile-Time (Consteval)

### Consteval (Immediate Functions)
C++20 introduced the **`consteval`** keyword. Functions marked `consteval` are known as **immediate functions**:
- An immediate function **must** evaluate at compile-time; if it cannot be evaluated as a constant expression, a compilation error results.
- Consteval functions cannot be called with runtime arguments.

```cpp
consteval int greater(int x, int y) {
    return (x > y ? x : y);
}

int main() {
    constexpr int g = greater(5, 6); // OK: evaluates at compile-time
    int a = 5;
    // greater(a, 6); // COMPILE ERROR: 'a' is a runtime variable!
}
```

### Checking for Compile-Time Context: `std::is_constant_evaluated()` vs `if consteval`
- **`std::is_constant_evaluated()`** (C++20 `<type_traits>`):
  - Returns `true` if the compiler is currently evaluating the expression as a required constant expression. It is also `true` during the **trial** compile-time evaluation of a `const` integral variable's initializer and of a static/global variable's initializer (see [Chapter 5](../5_Constants_and_Strings/Readme.md#where-compile-time-evaluation-is-required-manifestly-constant-evaluated)).
  - Returns `false` in non-constant contexts.
  - Caveat: It strictly checks if compile-time evaluation is *forced*, not just if the compiler happens to optimize it at compile-time.
- **`if consteval`** (C++23):
  - Introduced in C++23 as a direct language keyword replacement for `if (std::is_constant_evaluated())`.
  - Fixes subtle compiler diagnostic issues and provides cleaner, unmistakable syntax:

```cpp
constexpr int compute(int n) {
    if consteval {
        // Compile-time path: pure algorithm without external dependencies
        return n * n;
    } else {
        // Runtime path: can use hardware acceleration, system calls, or logging
        return n * n;
    }
}
```

> [!IMPORTANT]
> **Correction:** when the context does not require a constant expression, the optimizer may still fold the call at compile-time (as-if rule). `std::is_constant_evaluated()` then returns **`false`**, and the folded result is the one the runtime branch would produce. So it means *"the compiler is being forced to evaluate this at compile-time"*, not *"this is evaluating at compile-time"*.

#### The Issues `if consteval` Fixes
1. **`if constexpr (std::is_constant_evaluated())` is always `true`.** The condition of `if constexpr` is itself a required constant expression, so the runtime branch is dead code. GCC warns *"always evaluates to true"*. `if consteval` has no condition, so this mistake cannot be written.
2. **Calling `consteval` functions with parameters.** Inside `if (std::is_constant_evaluated()) { ... }`, a `consteval` function cannot be called with the function's own parameters (*"'n' is not a constant expression"*). The first branch of `if consteval` is an **immediate function context**, so such calls are allowed there.

```cpp
consteval int square(int x) { return x * x; }

constexpr int squareAnywhere(int n) {
    if (std::is_constant_evaluated()) {
        // return square(n);   // ERROR: 'n' is not a constant expression
        return n * n;
    }
    return n * n;
}

constexpr int squareAnywhere23(int n) {
    if consteval { return square(n); }   // OK in C++23: immediate function context
    else         { return n * n; }
}
```

> [!NOTE]
> `if consteval` needs GCC 12+ or Clang 14+; g++ 11 does not support it. Use the feature-test macro `__cpp_if_consteval` to choose between the two forms, as in `10_if_consteval_and_is_constant_evaluated.cpp`.

#### Trial Evaluation Surprise

```cpp
int y{ 0 };
const int a{ std::is_constant_evaluated() ? y : 1 };   // a == 1 !
```

The compiler first tries the initializer at compile-time with `true`: it reads `y`, which is not a constant expression, so the trial fails. It then initializes `a` at runtime with `false`, which picks `1`.

### Forcing a Constexpr Call to Compile-Time with a Consteval Helper
The downside of consteval functions is that such functions can't evaluate at runtime, making them less flexible than constexpr functions, which can do either. It would still be useful to have a convenient way to force constexpr functions to evaluate at compile-time (even when the return value is being used where a constant expression is not required), so that we can explicitly force compile-time evaluation when possible, and runtime evaluation when we can't.

The technique: pass the call through a `consteval` helper. Its argument must be a constant expression, so the inner constexpr call is forced to evaluate at compile-time:

```cpp
consteval auto forceCompileTime(auto value) { return value; }   // C++20 abbreviated function template

std::cout << compare(5, 6);                    // compiler's choice (often runtime)
std::cout << forceCompileTime(compare(5, 6));  // compare(5, 6) runs at compile-time
```

### Local Variables in Constexpr Functions
- Constexpr and consteval functions **can use non-const local variables**.
- Mutable local variables are completely valid inside constexpr functions (allowed since C++14). They can be modified in loops and conditional branches during compile-time evaluation.

```cpp
constexpr int sumTo(int n) {
    int sum = 0; // Mutable local variable
    for (int i = 1; i <= n; ++i) {
        sum += i; // Modified at compile-time
    }
    return sum;
}
```

### Using Function Parameters and Local Variables in Nested Constexpr Calls
When a constexpr (or consteval) function is being evaluated at compile-time, any other functions it calls are required to be evaluated at compile-time.

Perhaps surprisingly, a constexpr function can pass its parameters (which aren't constexpr) and local variables as arguments to other constexpr functions:
- When a constexpr function is evaluated at compile-time, the compiler tracks the values of all parameters and local variables.
- Therefore, within that specific compile-time evaluation context, those values are known constant expressions to the compiler and can be safely forwarded to nested constexpr calls.

### Can a Constexpr Function Call a Non-Constexpr Function?
- **Yes**, but **only when the constexpr function is being executed at runtime**.
- If a constexpr function attempts to call a non-constexpr function during compile-time evaluation, compilation fails because the compiler cannot resolve the non-constexpr function's return value.
- **Before C++23**, a constexpr function for which **no** argument values could ever produce a constant expression was ill-formed (no diagnostic required). So `constexpr int foo(int x) { return getValue(x); }` with a non-constexpr `getValue()` was not allowed, and examples add a path such as `if (x < 0) return 0;` that avoids the non-constexpr call. **C++23 (P2448R2)** removed that rule (GCC 13+). It also allows non-literal parameter and return types.

> [!WARNING]
> Avoid calling non-constexpr functions from inside a constexpr function unless guarded by `if consteval` or `if (std::is_constant_evaluated())`. Always test your constexpr functions in a required constant expression context (`constexpr int val = func();`) to ensure they don't break at compile-time.

### Consteval Rules
- Every call must produce a constant expression. `consteval` functions are implicitly inline.
- A constexpr function may call a `consteval` function with constant arguments (e.g. literals), but **not** with its own parameters (*"'b' is not a constant expression"*).
- **C++23 P2564R3** (*"consteval needs to propagate up"*, a defect report against C++20, GCC 14+) relaxes this **only** for **templated** constexpr functions, lambdas, and defaulted special members: those silently become immediate functions themselves, so they compile but can then only be called at compile-time. A plain (non-template) constexpr function still gets the error (verified with `g++-14 -std=c++23`).
- The **address** of a `consteval` function may only be taken inside another immediate function context; a pointer to it must never reach runtime code (*"taking address of an immediate function"*).
- A `consteval` virtual function may only be overridden by `consteval` functions (and vice versa).
- `consteval` and `constexpr` cannot be combined on one function.

```cpp
consteval int square(int x) { return x * x; }
consteval int applyTwice(int x) { auto fn{ &square }; return fn(fn(x)); }  // OK: immediate context
constexpr int addSquareOfThree(int v) { return square(3) + v; }            // OK: constant argument
// auto p{ &square };   // ERROR in runtime code: taking address of an immediate function
```

### When Should I Constexpr a Function?
As a general rule, if a function **can** be evaluated as part of a required constant expression, it **should** be made `constexpr`.

#### Pure Functions
A **pure function** is a function that:
1. Always produces the same output when given the same arguments.
2. Has **no side effects** (does not modify static/global state, does not perform I/O, does not modify out-parameters).

> [!TIP]
> Pure functions should almost always be declared `constexpr`.
> Note that in C++23, constexpr functions are allowed to declare and modify `static` local variables in branches that are unreached during constant evaluation.

> [!IMPORTANT]
> **Correction / precision:** in C++23 a constexpr function may **declare** a `static` (or `thread_local`) local variable, but a compile-time evaluation that reaches that declaration fails. So the static local can only be used and modified when the function runs at **runtime**. The one exception: a **`static constexpr`** local (C++23, P2647) is usable during compile-time evaluation, because it can never be modified. g++ 11 rejects both; GCC 13+ supports them.

### Why Not Constexpr Every Function?
1. **Interface Commitment**: `constexpr` is part of a function's public interface. If you mark a function `constexpr`, callers may rely on using it in compile-time contexts. Removing `constexpr` later is an API-breaking change.
2. **Suitability**: If a function inherently relies on runtime state (e.g. system clocks, user input, thread synchronization, dynamic OS handles), it cannot be evaluated at compile-time and should not be marked `constexpr`.
3. **Debugging Complexity**: You cannot set breakpoints or step through compile-time evaluated code with standard runtime debuggers (`gdb`, `lldb`).
4. **Build Time**: compile-time work costs build time. A heavy constexpr computation runs in every build of every file that triggers it.

### 📁 Code Examples for Section 2
- [`7_consteval_usage.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/7_consteval_usage.cpp): Demonstrates `consteval` immediate functions, enforcing compile-time evaluation and showing compiler errors on runtime arguments.
- [`8_consteval_force_constexpr_at_compile_time.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/8_consteval_force_constexpr_at_compile_time.cpp): The `forceCompileTime()` consteval helper: the same `compare(5, 6)` call prints `runtime` when printed directly and `compile-time` when passed through the helper; also shows that `constexpr` structured bindings need C++26.
- [`10_if_consteval_and_is_constant_evaluated.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/10_if_consteval_and_is_constant_evaluated.cpp): Demonstrates dual execution paths using `std::is_constant_evaluated()` (C++20) and `if consteval` (C++23).
- [`17_is_constant_evaluated_pitfalls.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/17_is_constant_evaluated_pitfalls.cpp): `if constexpr (std::is_constant_evaluated())` is always true, the trial-evaluation surprise (`a == 1`), and why `consteval` calls with parameters need `if consteval`.
- [`18_consteval_rules.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/18_consteval_rules.cpp): Taking the address of a `consteval` function, constexpr calling consteval with literals vs parameters, `consteval` virtual overriding, `consteval constexpr` being rejected, and (GCC 14+) P2564 turning a constexpr **template** into an immediate function.

---

## 3 — Constinit and Compile-Time Variable Initialization (C++20)

### The `constinit` Keyword
C++20 introduced the **`constinit`** keyword to address initialization order problems in static and global variables.

`constinit` asserts that a variable with **static storage duration** (global variables, static member variables, static local variables) or **thread storage duration** is initialized with a constant expression during compile-time static initialization.

```cpp
constexpr int calculateOffset() { return 1024; }

// Enforces compile-time initialization:
constinit int g_bufferSize = calculateOffset(); // OK

// constinit int g_bad = std::rand(); // COMPILE ERROR: std::rand() is not a constant expression!
```

### `constinit` vs `constexpr` vs `const`

| Specifier | Evaluated At | Enforces Constness (Immutable)? | Storage Duration |
|---|---|---|---|
| **`const`** | Runtime or Compile-time | **Yes** (read-only) | Any |
| **`constexpr`** | Compile-time | **Yes** (implies `const`) | Any |
| **`constinit`** | **Compile-time** | **No** (remains mutable at runtime!) | Static or Thread-local only |

```cpp
constinit int g_counter = 0; // Initialized at compile-time

void increment() {
    ++g_counter; // OK: mutable at runtime!
}
```

### Solving the Static Initialization Order Fiasco (SIOF)
The **Static Initialization Order Fiasco (SIOF)** occurs when a global/static variable in one translation unit depends on a dynamically initialized global/static variable in another translation unit. Because the order of dynamic initialization between translation units is undefined in C++, variables may be accessed before they are initialized, leading to undefined behavior and hard-to-reproduce crashes.

> [!IMPORTANT]
> `constinit` completely prevents SIOF by guaranteeing that the variable is initialized during the **constant static initialization phase**, which is guaranteed to occur **before** any dynamic initialization takes place.
>
> **Precision:** it guarantees that **this** variable is ready before any dynamic initializer runs, so dynamic initializers in other files can safely read it. It cannot help a variable that genuinely needs runtime initialization (that variable simply fails to compile with `constinit`), and it does not change destruction order at program exit.

### `constinit` Rules
- Only for variables with **static or thread storage duration**. `constinit int x{1};` as an ordinary local is an error.
- Without `constinit`, a static variable whose initializer is not a constant expression silently falls back to runtime initialization. With `constinit`, that is a **compile error** (*"does not have a constant initializer"*).
- Because a `constinit` variable may change at runtime, its value is **not usable in constant expressions** (`constinit int a{1}; constinit int b{a};` is an error).
- `constinit` and `constexpr` cannot be combined (constexpr already guarantees constant initialization). `constinit const` is allowed: compile-time initialized and read-only.
- `constinit` may also be written on an `extern` declaration (`extern constinit int g;`). Other files then know the variable needs no runtime initialization, so the compiler can skip initialization checks. This matters most for `thread_local` variables, whose access otherwise goes through a hidden initialization check.
- The type may have a non-trivial destructor: `constinit` only covers initialization. The object is still destroyed at program exit.

```cpp
constinit const int g_limit{ 500 };              // compile-time init, read-only
constinit thread_local int t_perThread{ 7 };     // no hidden lazy-init check on access
extern constinit int g_declaredHere;             // declaration with constinit
// constinit int g_copy{ g_counter };            // ERROR: g_counter is not usable in a constant expression
```

### 📁 Code Examples for Section 3
- [`9_constinit_usage.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/9_constinit_usage.cpp): Demonstrates C++20 `constinit` guaranteeing compile-time initialization of global and static local variables while preserving runtime mutability.
- [`19_constinit_rules.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/19_constinit_rules.cpp): `constinit const`, `constinit thread_local`, `extern constinit`, a `constinit` object with a non-trivial destructor, and the errors for runtime initializers, reading another `constinit` variable, combining with `constexpr`, and ordinary locals.

---

## 4 — Evolution of Constexpr Across C++ Standards

The capabilities of `constexpr` have expanded dramatically since its inception in C++11:

```mermaid
timeline
    title Evolution of Compile-Time Programming in C++
    2011 : C++11 : constexpr introduced : single return statement : recursion only : no local vars
    2014 : C++14 : Relaxed constexpr : loops allowed : mutable local variables : void return types
    2017 : C++17 : constexpr lambdas : if constexpr : inline constexpr variables
    2020 : C++20 : consteval immediate functions : constinit keyword : is_constant_evaluated : transient vector/string : virtual constexpr
    2023 : C++23 : if consteval syntax : static local vars allowed in constexpr : relaxed literal requirements
```

| C++ Standard | Major Feature Enhancements |
|---|---|
| **C++11** | • Introduced `constexpr` for functions and variables.<br>• Highly restrictive: functions could only contain a single `return` statement.<br>• No mutable local variables, no loops (`for`, `while`), no branches (`if`, `switch`). Everything had to be expressed using recursion and the conditional operator (`?:`).<br>• `constexpr` non-static member functions were implicitly `const`; `void` return type not allowed. |
| **C++14** | • Substantially relaxed: multiple statements, loops (`for`, `while`), and conditional branching (`if`, `switch`) permitted.<br>• Mutable local variables and `void` return types allowed.<br>• Member functions can modify class member data during compile-time execution (no longer implicitly `const`). |
| **C++17** | • Lambdas implicitly `constexpr` when possible ([Section 6](#6--constexpr-and-consteval-lambdas)).<br>• `if constexpr` ([Section 5](#5--if-constexpr-c17)).<br>• `static constexpr` data members implicitly inline; `inline constexpr` variables ([Chapter 5](../5_Constants_and_Strings/Readme.md#global-constants-in-headers-linkage-and-inline-constexpr-c17)).<br>• More of the standard library `constexpr` (e.g. `std::array` non-const access, `std::string_view`, `std::char_traits`). |
| **C++20** | • Introduced `consteval` (immediate functions that must evaluate at compile-time).<br>• Introduced `constinit` (guaranteed compile-time static initialization without `const`).<br>• Introduced `std::is_constant_evaluated()` in `<type_traits>`.<br>• Permitted **transient dynamic allocation** (`constexpr std::vector` and `constexpr std::string` can allocate heap memory during compile-time evaluation, provided it is freed before compile-time ends). Library support: GCC 12+; g++ 11 supports only raw `new`/`delete` ([Section 8](#8--dynamic-allocation-during-constant-evaluation-transient-allocation-c20)).<br>• `virtual` constexpr functions and `dynamic_cast` permitted.<br>• `try`/`catch` allowed as long as no exception is actually thrown.<br>• Uninitialized local variables (assigned before being read); changing the active member of a `union`; `constexpr` destructors ([Chapter 15](../15_More_on_Classes/Readme.md)); `typeid` on polymorphic objects; `asm` (if not evaluated); most of `<algorithm>` and `<numeric>`. |
| **C++23** | • Introduced `if consteval` as a cleaner, robust replacement for `if (std::is_constant_evaluated())`.<br>• Permitted `static` local variables and `thread_local` variables inside constexpr functions (in branches unreached at compile-time).<br>• Relaxed requirements on non-literal variable types in unreached branches.<br>• `goto` and labels (when not evaluated); `static constexpr` locals usable at compile-time (P2647); no "must be constant-evaluable for some arguments" rule, non-literal parameter/return types (P2448); `consteval` propagation for constexpr templates, lambdas, and defaulted special members (P2564, also a C++20 defect report).<br>• More library: `std::unique_ptr`, `std::type_info::operator==`, some `<cmath>` functions (`std::abs`, `std::fmin`, ...).<br>• g++ 11 implements none of these core-language items; all verified on `g++-14 -std=c++23`. |
| **C++26** *(status checked with `g++-14 -std=c++26`)* | • Casting from `void*` to the original type (P2738): **works on GCC 14**.<br>• `static_assert` with computed messages (P2741): **works on GCC 14**.<br>• Throwing **and** catching exceptions during constant evaluation (P3068): not yet in GCC 14.<br>• `constexpr` placement `new` (P2747): not yet in GCC 14.<br>• `constexpr` structured bindings (P2686), `constexpr auto [a, b]{ f() };`: not yet in GCC 14.<br>• More `<cmath>` functions `constexpr`. |

### What a Constexpr Function May Contain

| Feature | Allowed since |
|---|---|
| Single `return` statement, recursion, `?:` | C++11 |
| Local variables, loops, `if`/`switch`, `void` return | C++14 |
| Modifying objects created during the evaluation | C++14 |
| Uninitialized locals, `try`/`catch`, `asm` | C++20 |
| `virtual`, `dynamic_cast`, `typeid`, switching the active `union` member | C++20 |
| Transient `new`/`delete` | C++20 |
| `goto`, `static`/`thread_local` locals, non-literal variables | C++23 (only if not evaluated at compile-time) |
| Coroutines (`co_await`, `co_yield`, `co_return`) | Never |

### 📁 Code Examples for Section 4
- [`13_constexpr_function_body_rules.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/13_constexpr_function_body_rules.cpp): One function per standard: C++11 recursion, C++14 loops and `void` functions, C++20 uninitialized locals, `try`/`catch`, union member switching, constexpr `virtual` and `dynamic_cast`, all checked with `static_assert`; C++23 additions shown as comments.

---

## 5 — `if constexpr` (C++17)
- `if constexpr (condition)` chooses a branch at compile-time. The condition must be a **constant expression**.
- Inside a **template**, the branch that is not taken (the **discarded statement**) is **not instantiated**. Its code only has to be valid for the types that actually take it, so each branch can use operations that only some types support:

```cpp
template <typename T>
std::string describe(const T& value)
{
    if constexpr (std::is_integral_v<T>) return "integer " + std::to_string(value);
    else                                 return "text " + std::string{ value };
}
```

- With a plain `if`, `describe(std::string{...})` would not compile: both branches would be instantiated, and `std::to_string(std::string)` does not exist.
- Branches may deduce **different return types** (`auto`), because only one branch exists per instantiation.

> [!WARNING]
> Outside a template, both branches are still **fully checked** (names must exist, types must match). Only the generated code is dropped. `if constexpr (false) { undeclared(); }` in `main()` is an error.

> [!CAUTION]
> `if constexpr (std::is_constant_evaluated())` is a bug: it is always `true` (see [Section 2](#the-issues-if-consteval-fixes)).

| | **`if constexpr (cond)`** (C++17) | **`if consteval`** (C++23) |
|---|---|---|
| Picks a branch based on | A constant **condition** | **Where** the function is being evaluated |
| Typical use | Type-dependent code in templates | Different compile-time and runtime implementations |

### 📁 Code Examples for Section 5
- [`11_if_constexpr.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/11_if_constexpr.cpp): A `describe()` template whose branches use type-specific operations, `unwrap()` deducing different return types per branch, and the errors for a non-constant condition and for discarded code outside a template.

---

## 6 — Constexpr and Consteval Lambdas
- Since **C++17**, a lambda's call operator is **implicitly constexpr** whenever it meets the constexpr function requirements. (In C++14, lambdas could never be used in constant expressions.)

```cpp
auto square{ [](int x) { return x * x; } };
static_assert(square(4) == 16);
std::array<int, square(3)> arr{};     // usable as a template argument
```

- Writing `constexpr` after the parameter list documents the intent: `[](int x) constexpr { ... }`. If the body could never be constant-evaluated, the program is ill-formed (GCC reports it only when the lambda is used in a constant expression).
- Captured variables are usable at compile-time if their values are constant expressions.
- **C++20:** `consteval` after the parameter list makes every call compile-time only: `[](int x) consteval { return 2 * x; }`.
- Constexpr lambdas also run at runtime with runtime arguments, like constexpr functions.

### 📁 Code Examples for Section 6
- [`12_constexpr_and_consteval_lambdas.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/12_constexpr_and_consteval_lambdas.cpp): Implicitly constexpr lambda used in `static_assert` and as a `std::array` size, explicit `constexpr` lambda, a capturing lambda, a `consteval` lambda, and the error when calling it with a runtime value.

---

## 7 — Compile-Time Validation with `throw`
- A `throw`-expression may appear in a constexpr function. If it is **not evaluated**, the call can still be a constant expression.
- If it **is** evaluated during compile-time evaluation, the call is not a constant expression, so the compiler reports an **error**. At runtime, the same function throws a normal exception:

```cpp
constexpr int checkedPercent(int v)
{
    if (v < 0 || v > 100) throw std::out_of_range{ "percent must be in [0, 100]" };
    return v;
}
constexpr int ok{ checkedPercent(80) };      // fine
// constexpr int bad{ checkedPercent(150) }; // compile ERROR
checkedPercent(userInput);                   // runtime: throws std::out_of_range
```

> [!TIP]
> One function therefore gives a **compile error** for bad constants and an **exception** for bad runtime input. (C++26 allows exceptions to be thrown and caught during constant evaluation, P3068.)

### 📁 Code Examples for Section 7
- [`14_compile_time_validation_with_throw.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/14_compile_time_validation_with_throw.cpp): `checkedPercent()` accepted at compile-time for 80, rejected at compile-time for 150, and throwing a caught `std::out_of_range` at runtime.

---

## 8 — Dynamic Allocation During Constant Evaluation (Transient Allocation, C++20)
- `new`/`delete` (and `std::allocator`) may be used during a constant evaluation, if every allocation is freed before **that** evaluation ends (**transient** allocation).

```cpp
constexpr int sumOfSquares(int n)
{
    int* data{ new int[n] };
    /* fill and sum */
    delete[] data;            // freed in the same evaluation: OK
    return sum;
}
```

> [!WARNING]
> Memory still allocated when the evaluation ends is an error (*"allocated storage has not been deallocated"*), and so is keeping a pointer to it: `constexpr int* p{ new int{1} };` (**non-transient** allocation). Compile-time heap memory cannot survive into the running program.

- This is what makes `std::vector` and `std::string` usable **inside** constexpr functions (C++20, GCC 12+ libstdc++), but a `constexpr std::vector` **variable** is still impossible.

> [!TIP]
> Pattern: compute with a temporary `std::vector`, then copy the result into a `std::array`, which owns no heap memory, to keep it as a `constexpr` variable.

### 📁 Code Examples for Section 8
- [`15_transient_allocation.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/15_transient_allocation.cpp): `new[]`/`delete[]` inside a `static_assert`-checked constexpr function, the leak and non-transient errors, and the GCC 12+ `std::vector` version as comments.

---

## 9 — Compiler Limits and Compile-Time Lookup Tables
Compilers cap constant evaluation so that a bad constexpr call cannot hang the build. Hitting a cap is a compile error.

| Limit | GCC flag (g++ 11 default) | Clang | MSVC |
|---|---|---|---|
| Recursion depth | `-fconstexpr-depth=512` | `-fconstexpr-depth` | `/constexpr:depth` |
| Iterations of one loop | `-fconstexpr-loop-limit=262144` | (counted in steps) | (counted in steps) |
| Total operations | `-fconstexpr-ops-limit=33554432` | `-fconstexpr-steps` | `/constexpr:steps` |

A common use of constexpr functions: build a **lookup table** at compile-time, so the program only contains the finished data.

```cpp
template <std::size_t N>
constexpr std::array<unsigned long long, N> makeFactorialTable() { /* loop */ }

constexpr auto factorials{ makeFactorialTable<21>() };   // 20! is the largest that fits in 64 bits
```

### 📁 Code Examples for Section 9
- [`16_constexpr_limits_and_lookup_tables.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/16_constexpr_limits_and_lookup_tables.cpp): A compile-time factorial table read with a runtime index, plus the recursion-depth and loop-limit errors (`factorialRec(600)`, `sumTo(1'000'000)`).

---

## 10 — Portability: `<cmath>` and Constexpr
- Up to C++23, `std::sqrt`, `std::pow`, `std::sin`, ... are **not** `constexpr`. (C++23 P0533 made only simple ones `constexpr`, such as `std::abs`, `std::fmin`, `std::floor`; C++26 extends this.)

> [!CAUTION]
> GCC treats many math functions as built-ins and folds them anyway, so `constexpr double r{ std::sqrt(2.0) };` **compiles on GCC, even with `-pedantic-errors`**. Clang and MSVC reject it.

> [!TIP]
> Portable fix: write the computation as your own constexpr function (e.g. Newton's method for square roots).

### 📁 Code Examples for Section 10
- [`20_cmath_constexpr_portability.cpp`](file:///home/prashanth/Learnings/learncpp/OOPs/F_Constexpr_functions/20_cmath_constexpr_portability.cpp): A portable `constexprSqrt()` (Newton's method) checked with `static_assert`, compared with the GCC-only `constexpr std::sqrt`.
