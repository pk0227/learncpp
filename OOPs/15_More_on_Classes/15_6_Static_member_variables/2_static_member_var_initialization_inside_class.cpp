#include <iostream>

class Something
{
private:
    // Ways to initialize a static member INSIDE the class (s_idGenerator is incremented below, so it
    // must stay modifiable: only the last two options compile with s_idGenerator++):
    //static const int s_idGenerator { 1 };      // in-class init works for const integral types, but const cannot be incremented
    //static constexpr int s_idGenerator { 1 };  // constexpr member variables are implicitly inline (C++17), but also const
    //static inline int s_idGenerator { 1 };     // This is recommended for modifiable static members (C++17)
    static inline auto s_idGenerator { 1 };      // Only static members may use type deduction (auto and CTAD)
                                                 // Non-static members may not use auto or CTAD.
    int m_id {};

public:
    // grab the next value from the id generator
    Something() : m_id { s_idGenerator++ }
    {
    }

    int getID() const { return m_id; }
};

int main()
{
    Something first{};
    Something second{};
    Something third{};

    std::cout << first.getID() << '\n';
    std::cout << second.getID() << '\n';
    std::cout << third.getID() << '\n';
    return 0;
}
