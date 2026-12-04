#include <iostream>
#include <string_view>
// consteval (C++20) makes getPetName an immediate function: EVERY call must be evaluated at
// compile-time, so the argument must be a constant expression (a constexpr Pet below).
// That is too strict for a real enum-to-string helper: a Pet read from the user or from a file
// could never be converted. Prefer constexpr (the commented line): it works at compile-time for
// constants AND at runtime for ordinary variables.
// (consteval vs constexpr in depth: F_Constexpr_functions, Section 2.)

enum Pet
{
    Cow,
    Horse,
    Dog,
    Goat,
    Cat
};

//constexpr std::string_view getPetName(const Pet& pet) 
consteval std::string_view getPetName(const Pet& pet) 
{
    switch(pet)
    {
        case Cow:   return "Cow";
        case Horse: return "Horse";
        case Dog:   return "Dog";
        case Goat:  return "Goat";
        case Cat:   return "Cat";
        default:    return "???";
    }
}

int main()
{
    // Pet pet{Cow};               // error: the value of ‘pet’ is not usable in a constant expression, especially consteval function
    constexpr Pet pet{Cow};
    // pet = Horse;            // error: assignment of read-only variable ‘pet’

    std::cout << "Your Pet is " << getPetName(pet) << "\n";

    return 0;
}