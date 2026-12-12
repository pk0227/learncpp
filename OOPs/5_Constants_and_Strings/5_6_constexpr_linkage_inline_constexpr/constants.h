// 5_6_constexpr_linkage_inline_constexpr/constants.h
// Global constants shared through a header.
//
// constexpr at namespace scope is implicitly const, and const namespace-scope variables have
// INTERNAL linkage. So every .cpp that includes this header gets its OWN copy of g_internal
// (legal, no ODR violation, but duplicated storage and different addresses).
//
// C++17 inline constexpr makes the variable an inline variable: every .cpp refers to the SAME
// single object (one address). This is the recommended way to define global constants in headers.
#pragma once

constexpr int g_internal{ 42 };        // one copy per translation unit
inline constexpr int g_inline{ 42 };   // one copy for the whole program (C++17)

const int* addrInternalFromOther();
const int* addrInlineFromOther();
