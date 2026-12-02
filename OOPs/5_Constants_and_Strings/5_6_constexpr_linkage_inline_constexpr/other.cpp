// 5_6_constexpr_linkage_inline_constexpr/other.cpp
// A second translation unit that includes the same header and reports the addresses it sees.
#include "constants.h"

const int* addrInternalFromOther() { return &g_internal; }
const int* addrInlineFromOther() { return &g_inline; }
