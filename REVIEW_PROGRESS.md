# Review Progress

Tracks which chapters and sections have been reviewed with [REVIEW_METHODOLOGY.md](REVIEW_METHODOLOGY.md). Update this file at the end of every review session.

**Status legend:** ✅ reviewed (all checklist steps) · 🟡 partly reviewed (see open items) · ⬜ not started

## Completed passes across all chapters

| Pass | Scope | Status |
|---|---|---|
| "4-gate" pass (older workflow): Readme.md created from Readme.txt, synced, examples linked and compiled | All 21 OOPs chapters (5, 10–28, F) | ✅ (rules merged into REVIEW_METHODOLOGY.md) |
| constexpr coverage (C++20/23 verified, C++26 notes) | Chapters 5, 10–27, F; summary list in Chapter 14 §3 | ✅ |
| Declaration keyword cheat sheet created | `Declaration_Keywords_Cheat_Sheet.md` | ✅ |

## Section-by-section review (full checklist)

| Chapter | Section | Status | Open items |
|---|---|---|---|
| 14 Introduction to Classes | 1. Introduction to Classes | 🟡 | Steps 3 (re-run existing examples), 7 (txt/md parity), 8 (aggregate definition also in Chapter 13), 9 (interview notes) |
| 14 | 2. Member Functions | 🟡 | Steps 3, 7, 9 |
| 14 | 3. Const Class Objects, Const Member Variables, Const Member Functions | 🟡 | Steps 3, 7, 9 |
| 14 | 4. Public and Private Members, Access Specifiers | ⬜ | **Next** |
| 14 | 5–15 | ⬜ | |
| All other chapters | — | ⬜ | |

## Known pending items

- About 30 blank lines lost in earlier edits could not be restored automatically (F `Readme.txt` ~10, Chapter 14 `Readme.txt` ~9, Chapter 12 example files ~7, an F example file ~3, Chapter 14 `Readme.md` ~1). Restore by hand when those sections are reviewed.
- `<mdspan>` is not available on GCC 11/14; `std::mdarray` C++26 status unverified (Chapter 17).
- `tools/audit_oops_curriculum.py` reports 6 files that fail `g++ -std=c++20 -fsyntax-only` (fix in Step 3 when their chapter is reviewed):
  - `OOPs/5_Constants_and_Strings/5_3_numeral_systems.cpp`
  - `OOPs/12_References_and_Pointers/12_9_std_optional/1_std_optional_ref_wrap.cpp`
  - `OOPs/16_Dynamic_arrays_std_vector/16_2_.../2_containers_unsigned_length_subscript_issue.cpp`
  - `OOPs/16_Dynamic_arrays_std_vector/16_9_.../2_capacity_on_resizing_vector.cpp`
  - `OOPs/16_Dynamic_arrays_std_vector/16_10_.../2_resize_issue_stack_using_vector.cpp`
  - `OOPs/16_Dynamic_arrays_std_vector/16_10_.../4_stack_operations_using_vector.cpp`
- The audit's 2 "unlinked" files in Chapter 14 (`14_2_Member functions/6_odr_implicit_inline/file_a.cpp`, `main.cpp`) are a false positive: the folder is linked as a multi-file example.

## Session log

| Date | Agent / IDE | Work done |
|---|---|---|
| (earlier) | Kiro | constexpr pass over all chapters; cheat sheet created |
| (earlier) | Kiro | Chapter 14 §1–3: Steps 1, 2, 4, 5, 6 and cheat-sheet updates done |
