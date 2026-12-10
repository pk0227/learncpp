#!/bin/bash
# Usage: tools/check_examples.sh file.cpp...
# Compiles and runs each file on every available compiler/standard, shows warnings,
# then uncomments each "// ERROR" line one at a time and checks that it fails to compile.
# Compilers: g++ (system GCC 11) with c++20/23, g++-14 (if installed) with c++20/23/26.
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
configs=("g++ -std=c++20" "g++ -std=c++23")
if command -v g++-14 >/dev/null 2>&1; then
  configs+=("g++-14 -std=c++20" "g++-14 -std=c++23" "g++-14 -std=c++26")
fi
err_configs=("g++ -std=c++20")
if command -v g++-14 >/dev/null 2>&1; then err_configs+=("g++-14 -std=c++23"); fi
for f in "$@"; do
  echo "=== $f"
  for c in "${configs[@]}"; do
    if $c -Wall -Wextra "$f" -o "$tmp/bin" 2>"$tmp/err"; then
      out=$(echo 3 | "$tmp/bin" 2>&1 | tr '\n' '|' | cut -c1-110)
      w=$(grep warning "$tmp/err" | sed 's/.*warning: //' | sort -u | tr '\n' ';' | cut -c1-120)
      echo "  [$c] $out"
      if [ -n "$w" ]; then echo "     warnings: $w"; fi
    else
      echo "  FAIL [$c] $(grep -m1 error "$tmp/err" | sed 's/.*error: //' | cut -c1-110)"
    fi
  done
  grep -nE '^\s*//.*ERROR' "$f" | while IFS=: read -r ln _; do
    sed "${ln}s#^\(\s*\)// \?#\1#" "$f" > "$tmp/t.cpp"
    for c in "${err_configs[@]}"; do
      if $c -fsyntax-only "$tmp/t.cpp" 2>"$tmp/err2"; then
        echo "  NOT-AN-ERROR [${c%% *}] line $ln: $(sed -n "${ln}p" "$f" | sed 's/^\s*//' | cut -c1-80)"
      else
        echo "  ok [${c%% *}] line $ln -> $(grep -m1 error "$tmp/err2" | sed 's/.*error: //' | cut -c1-85)"
      fi
    done
  done
done
