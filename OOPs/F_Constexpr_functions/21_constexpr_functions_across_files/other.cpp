// 21_constexpr_functions_across_files/other.cpp
// A second translation unit that uses the same constexpr function through the header.
#include "constexpr_math.h"

int twiceFromOtherFile(int x) { return twice(x); }
