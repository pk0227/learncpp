// 20_4_Command_line_arguments/3_constexpr_argument_parsing.cpp
// Demonstrates testing command line parsing code at compile time, then using it on real argv at runtime.
//
// - argc and argv only exist at runtime (the OS passes them to main), so they can never be constexpr.
//   But the code that PARSES an argument can be a constexpr function taking std::string_view. Then:
//     * static_assert tests the parser at compile time (valid input, invalid input, overflow),
//     * main() calls the same function on argv[i] at runtime.
// - std::string_view and std::optional are usable in constant expressions (C++17), so a parser can
//   return std::optional<int> ("no value" for bad input) instead of throwing.
// - std::stoi / std::stringstream are never constexpr (they allocate, throw, or use streams).
//   std::from_chars for INTEGERS is constexpr since C++23 (P2291, __cpp_lib_constexpr_charconv
//   >= 202207L, GCC 13+; tested on GCC 14, not g++ 11). Floating-point from_chars is not constexpr.
// - Facts about argc/argv (checked against the standard): argc is the number of arguments and is
//   NOT guaranteed to be at least 1 (it can be 0 if the program is started with an empty argument
//   list); argv[argc] is always a null pointer, so argv has argc + 1 elements.
#include <charconv>
#include <iostream>
#include <limits>
#include <optional>
#include <string_view>
constexpr std::optional<int> parseInt(std::string_view text)   // hand-written: works in C++17/20
{
    if (text.empty())
        return std::nullopt;
    bool negative{ text.front() == '-' };
    if (negative || text.front() == '+')
        text.remove_prefix(1);
    if (text.empty())
        return std::nullopt;
    long long value{ 0 };
    for (char c : text)
    {
        if (c < '0' || c > '9')
            return std::nullopt;                   // not a digit
        value = value * 10 + (c - '0');
        if (value > static_cast<long long>(std::numeric_limits<int>::max()) + 1)
            return std::nullopt;                   // too large
    }
    if (negative)
        value = -value;
    if (value > std::numeric_limits<int>::max() || value < std::numeric_limits<int>::min())
        return std::nullopt;
    return static_cast<int>(value);
}
static_assert(parseInt("42") == 42);               // compile-time unit tests of the parser
static_assert(parseInt("-17") == -17);
static_assert(parseInt("+8") == 8);
static_assert(parseInt("2147483647") == 2147483647);
static_assert(parseInt("-2147483648") == std::numeric_limits<int>::min());
static_assert(!parseInt("2147483648"));            // overflow
static_assert(!parseInt("12a"));                   // invalid character
static_assert(!parseInt(""));
static_assert(!parseInt("-"));
#if defined(__cpp_lib_constexpr_charconv) && __cpp_lib_constexpr_charconv >= 202207L
constexpr std::optional<int> parseIntStd(std::string_view text)   // C++23: constexpr std::from_chars
{
    int value{};
    auto [ptr, ec]{ std::from_chars(text.data(), text.data() + text.size(), value) };
    if (ec != std::errc{} || ptr != text.data() + text.size())
        return std::nullopt;                       // error or trailing characters
    return value;
}
static_assert(parseIntStd("123") == 123);
static_assert(!parseIntStd("12x"));
static_assert(!parseIntStd("99999999999"));        // result_out_of_range
#endif
int main(int argc, char* argv[])
{
    std::cout << "argc = " << argc << '\n';
    for (int i{ 1 }; i < argc; ++i)                // argv[0] is usually the program name
    {
        std::optional<int> value{ parseInt(argv[i]) };   // same constexpr function, runtime input
        std::cout << "argv[" << i << "] = \"" << argv[i] << "\" -> ";
        if (value)
            std::cout << *value << '\n';
        else
            std::cout << "not a valid int\n";
    }
    std::cout << "argv[argc] is null: " << std::boolalpha << (argv[argc] == nullptr) << '\n';
    return 0;
}
