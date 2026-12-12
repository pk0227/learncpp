# Chapter Review Methodology (for humans and AI agents)

This file is the **single source of truth** for how chapters in this repo are reviewed, corrected and extended.
Any AI agent (Kiro, Codex, Claude Code, Copilot, Cursor, Gemini, Antigravity, ...) working in this repo must read this file and [REVIEW_PROGRESS.md](REVIEW_PROGRESS.md) **before** making changes, and follow them exactly.

---

## 1. Goal

- Reading this repo should be enough to **master C++ and crack any C++ interview**.
- Each chapter must give **full (close to 100%) coverage** of its topic up to **C++23**, with **C++26** as clearly marked notes.
- Every fact must be **correct and verified**. Every rule should have a **commented, compiled example**.
- Every topic is also viewed through the **declaration-keyword lens**: [Declaration_Keywords_Cheat_Sheet.md](Declaration_Keywords_Cheat_Sheet.md).

## 2. How the work happens

- The owner reads a chapter **section by section** (for example "Chapter 14, Sections 1–3") and asks the agent to review it.
- The agent runs the **checklist in Section 4** on exactly those sections, makes the changes, and reports.
- The owner reviews, then **commits and pushes himself**. Agents never commit, push, or delete branches unless explicitly asked.
- Progress is recorded in [REVIEW_PROGRESS.md](REVIEW_PROGRESS.md) so any agent can continue where the last one stopped.

## 3. Repo layout

| Path | What it is |
|---|---|
| `OOPs/<NN>_<Chapter>/Readme.txt` | Primary chapter notes (plain text). **Edit this first.** |
| `OOPs/<NN>_<Chapter>/Readme.md` | Markdown mirror of `Readme.txt` with tables, callouts and links. **Mirror every change here.** |
| `OOPs/<NN>_<Chapter>/<NN>_<section>/*.cpp` | Example programs for that section, numbered `1_...`, `2_...` |
| `Interview_Ready_Notes/<NN>_<Chapter>.txt` | Condensed interview notes per chapter |
| `Declaration_Keywords_Cheat_Sheet.md` | Every declaration keyword for variables and functions, C++98 → C++26 |
| `REVIEW_PROGRESS.md` | Which chapters/sections are reviewed, open gaps, next step |
| `tools/check_examples.sh` | Compiles/runs examples on all compilers and checks every `// ERROR` line |

---

## 4. The per-section review checklist (do ALL steps, in order)

### Step 1 — Read thoroughly
- Read the section in **both** `Readme.txt` and `Readme.md` completely. No skimming.
- Read **every** example file listed for the section (code and comments).

### Step 2 — Fact-check the existing content
- Check every statement against the C++ standard (cppreference / the papers) and the compilers.
- Look for statements that are **wrong**, **outdated** (changed in C++11/14/17/20/23/26), **incomplete** ("the only difference is..." when there are two), or **misleading**.
- Correct them in place. Mention each correction in the report.

### Step 3 — Verify the existing examples
- Run `tools/check_examples.sh <files>` on every example of the section.
- Fix examples that fail, produce warnings without an explaining comment, or whose comments claim something the code doesn't show.

### Step 4 — Build the complete topic map, then find the gaps  ⭐ (the most important step)
Before judging coverage, write down (for yourself) **everything an expert would expect under this topic**, then compare it with what the section actually covers. The topic map must include:
1. **Core rules** — what the feature is, what it guarantees, what it forbids.
2. **Sub-features and variants** — every form of the feature (e.g. for "const": const objects, const member variables, const member functions, const pointer vs pointer-to-const members, const and references).
3. **Lifetime/timing details** — when the rule starts and stops applying (e.g. an object is not const during its constructor and destructor).
4. **Interactions with other features** — how it combines with initialization, copying, moving, assignment, overloading, inheritance, virtual functions, templates, constexpr, threads, the standard library.
5. **Hidden costs and consequences** — what the feature silently disables or changes (e.g. a const member deletes assignment and turns moves into copies).
6. **Edge cases and traps** — undefined behavior, silent wrong behavior, surprising rules (e.g. `const_cast` on an object created const, shallow constness through pointers).
7. **Version history** — what changed in C++11, 14, 17, 20, 23, and what C++26 adds (e.g. `constexpr` member functions not implicitly const since C++14).
8. **Compiler/implementation notes** — where GCC differs from the standard or between versions.
9. **Best practices and guidelines** — C++ Core Guidelines, well-known idioms (e.g. Meyers' const/non-const overload idiom, the "M&M rule": mutable + mutex).
10. **Interview questions** — what interviewers typically ask about this topic, and the short correct answer.

Every item on the map that the section does not explain (or explains wrongly) is a **gap**. Fill every gap in Step 6.

**Before adding a gap, check the later chapters** (scan the next 2–3 chapters' `Readme.txt`, and the chapter that obviously owns the topic):
- If a later chapter covers the topic **in full depth**, add only a short summary here plus a link to it (no second full explanation).
- If a later chapter only mentions it, or nothing covers it, add it in full here.
- An introduction here plus a deep-dive later is **not** duplication. Duplication is the same full explanation in two places.

> Reference standard: the review of **Chapter 14, Section 3 (const class objects, const member variables, const member functions)** is the model of what "complete" means. It started with basic rules and ended with: const default-initialization rules, constness during construction/destruction, const member variables and their initialization, deleted default constructor, deleted assignment and copy-instead-of-move, Core Guidelines alternatives, const vs pointer-to-const members, static member functions can't be const, overload resolution and `std::as_const`, the Meyers duplication idiom and C++23 deducing this, `const_cast` legal vs UB, shallow constness and `propagate_const`, returning by const value, constexpr not implicitly const, volatile member functions, mutable rules/caching/thread safety, and the const-in-signature override trap.

### Step 5 — Check the topic against the cheat sheet
- From [Declaration_Keywords_Cheat_Sheet.md](Declaration_Keywords_Cheat_Sheet.md), list **every keyword/attribute that can apply** to the entity the section discusses (variable, data member, static member, free function, member function, static member function, constructor, destructor, lambda).
- For each applicable keyword, the section (or a linked chapter) must explain: **what it changes, how it behaves, implied keywords, invalid combinations, and an example**.
- Also check placement rules (e.g. which keywords are repeated on out-of-class definitions) and overloading rules.
- If the section is missing a keyword → add it (or a short summary with a link to the chapter that covers it in depth).
- If the **cheat sheet** is missing or wrong about something found here → fix the cheat sheet too.

### Step 6 — Add the missing content and examples
- Add the gaps from Steps 4 and 5 to `Readme.txt` first, then mirror them in `Readme.md` (tables, `> [!NOTE]`-style callouts, code blocks).
- Add new example files (next free number in the section folder) following Section 6 below. Link each new file in the section's "📁 Code Examples" list in `Readme.md`.
- Verify every new claim with the compilers (Section 5). Run `tools/check_examples.sh` on every new file.

### Step 7 — Keep Readme.txt and Readme.md in sync
- Compare the reviewed section in both files: every point in one must exist in the other (the `.md` may format it differently).
- Follow the content-preservation and formatting rules in Section 7.1.

### Step 8 — Fix the same fact elsewhere
- When a fact is corrected or a rule is added, search the other chapters and interview notes for the same statement (`grep -rn`) and fix them too (e.g. the aggregate definition appears in Chapters 13, 14, 23).

### Step 9 — Update the interview notes and the cheat sheet
- Add the new key points to `Interview_Ready_Notes/<NN>_<Chapter>.txt` in its existing style.
- Cheat sheet: update its rules, Section 10 "Where it's covered" (add rows for the reviewed section), Section 11 "Not covered yet", and add a Changelog line.
- Update [REVIEW_PROGRESS.md](REVIEW_PROGRESS.md).

### Step 10 — Report
Report to the owner, briefly and concretely:
- what was **corrected** (wrong/incomplete facts),
- what was **added** (gaps filled), with the new example files,
- **surprising compiler findings**,
- what changed in the **cheat sheet**,
- anything **not done** and why, and the suggested next section.

---

## 5. Verification rules

- Compilers on the owner's machine (Ubuntu 22.04):
  - `g++` = **GCC 11.4**, the system default. **Never change, upgrade, or remove it.** Never install a PPA compiler as the default.
  - `g++-14` (if installed) is used **by explicit name only**, for C++23/C++26 checks.
- Every "allowed / error / output" claim is compiled before it is written. Test snippets go in `/tmp` (scratch), not in the repo.
- Every example must compile and run on `g++ -std=c++20`. Newer features are guarded with **feature-test macros** (`__cpp_explicit_this_parameter`, `__cpp_lib_constexpr_vector`, `__cpp_static_call_operator`, ...) so g++ 11 still compiles the file.
- C++26 rules that no installed compiler implements are written as notes and marked **"(C++26, not in GCC 14)"**. Their status is checked against the adopted papers (open-std.org) or cppreference.
- When GCC disagrees with the standard (accepts invalid code, only warns, or has a bug), say so explicitly, naming the GCC version.
- Use the web only for standard/paper/compiler-support status; cite the source in the report.

## 6. Example file conventions

```cpp
// <section_folder>/<N>_<descriptive_name>.cpp
// One-line summary of what the file demonstrates.
//
// - Bullet explanations of every rule shown (the "why", versions, compiler notes).
// - Point to related files/chapters for depth.
#include <...>
... commented code: every non-obvious line has a trailing // comment ...
static_assert(...);                                   // compile-time proofs where possible
// static_assert(bad());                              // ERROR: <exact compiler diagnostic, short>
int main() { ... prints observable results ... }
```

- **Deliberate compile errors** are single commented lines starting with `// ` and containing `// ERROR: <reason>`, so each can be uncommented alone. `tools/check_examples.sh` uncomments each one and confirms it fails. If an error line only fails on one compiler (feature-guarded code), say so in the comment.
- Expected warnings (e.g. a deliberately buggy class) must be explained in the file's header comment.
- No `using namespace std;`. Brace initialization. Names follow the repo style (`m_` members, `s_` statics, `g_` globals).

## 7. Editing rules

- **Never lose existing content.** Edit in place; do not regenerate whole files from memory or tool output.
- Edit with a script that reads/writes with `newline=''` (Python) and anchors on **exact line text**. Terminal tool output often collapses blank lines, so never rewrite a file from displayed output.
- **Preserve line endings** per file: most files are LF, some are CRLF (e.g. `OOPs/23_Object_Relationships/Readme.txt`), some have no final newline.
- `Readme.txt` first, then `Readme.md`.
- Markdown links:
  - inside chapter Readmes, example links use `file:///home/prashanth/Learnings/learncpp/...` (existing style), with `%28`/`%29` for parentheses and `%20` for spaces in folder names;
  - cross-chapter links use relative paths (`../15_More_on_Classes/Readme.md#anchor`);
  - the cheat sheet uses repo-relative paths (`OOPs/<chapter>/Readme.md`) and names sections in words instead of deep anchors.
- After editing, validate every link and anchor (slug rule: lowercase, drop non-word characters except `-` and spaces, spaces → `-`).
- No unrequested refactors. No explanatory comments about the edit itself inside the notes.

### 7.1 Readme.md content preservation and formatting

**Preservation (most important):** `Readme.md` must contain everything `Readme.txt` says. Never summarize. Do not:
- merge separate subsections into one bullet,
- replace a reasoning chain ("why can't we do X? because Y") with just its conclusion,
- drop motivating intro sentences, best-practice rules, or `NOTE:` items because they look obvious.

Root cause of past losses: a model treated the source as something to *summarize and reformat* instead of *preserve and enhance*. Treat every sentence in `Readme.txt` as deliberate teaching content.

**Formatting:**

| Element | Rule |
|---|---|
| Title / TOC | `# Chapter N: Title`, then a numbered Table of Contents with working anchors, between `---` rules |
| Sections | Same numbering and names as `Readme.txt`; `---` between major sections; each section ends with `### 📁 Code Examples` (one bullet per file: what it demonstrates) |
| Key terms | **Bold** on first definition |
| Code names | Backticks: `` `push_back()` ``, `` `std::vector<T>` `` |
| `> [!WARNING]` | UB, crashes, data races, dangling, silent wrong behavior |
| `> [!IMPORTANT]` | Rules the reader must not forget |
| `> [!TIP]` | Best practices |
| `> [!CAUTION]` | Things that silently corrupt behavior |
| `> [!NOTE]` | Context and non-critical details |
| Comparisons | Markdown tables (convert ASCII tables) |
| Inline snippets | Short (5–15 lines) ` ```cpp ` snippets wherever syntax or an idiom is explained, next to the prose (never instead of it) |

**When a concept needs its own `.cpp` file:** a new concept, a common pitfall or bug pattern, a recommended best-practice alternative, or a comparison of two approaches. Not needed for pure definitions, topics already shown by another example in the section, or brief mentions covered by a later chapter.

## 8. Tools

- `tools/check_examples.sh <file.cpp>...` — compiles and runs each file with `g++ -std=c++20/23` and `g++-14 -std=c++20/23/26` (skips missing compilers), shows warnings, then uncomments every `// ERROR` line one at a time and reports `ok` (fails as intended) or `NOT-AN-ERROR`.
- `python3 tools/audit_oops_curriculum.py` — whole-repo health check for all OOPs chapters: `Readme.md`/`Readme.txt` size ratio (a ratio well below 1.0 suggests lost content), every `.cpp` compiled with `g++ -std=c++20 -fsyntax-only`, dead links, `.cpp` files not linked from `Readme.md`, broken TOC anchors. Run it at the end of a session. Note: files that need C++23 or intentionally contain errors are reported as compile errors; check them individually.

## 9. Keeping this file current

- When the owner and an agent agree on a change to the workflow, update **this file** in the same change.
- Agent-specific entry files (`AGENTS.md`, `.kiro/steering/`, ...) only point here. Do not copy rules into them.
