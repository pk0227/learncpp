// 21_constexpr_functions_across_files/constexpr_math.h
// The correct way to share a constexpr function between .cpp files: put the DEFINITION in a header.
//
// constexpr functions are implicitly inline. An inline function must be DEFINED in every
// translation unit that uses it. Including this header in each .cpp satisfies that rule,
// and the linker merges the copies into one.
#pragma once

constexpr int twice(int x) { return 2 * x; }

int twiceFromOtherFile(int x);
