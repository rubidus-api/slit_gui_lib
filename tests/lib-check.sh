#!/bin/sh
# Library checks (RFC-0001 section 10), run by tests/run.sh:
# - builds every source file under H6's flags (U9) for x64 and x86 (gcc) and arm64 (clang, if
#   present) and fails on any undefined symbol other than the library's own, Win32 imports and
#   memset/memcpy/memmove;
# - .text per unit (core, each module) at x64 -Os, and the whole against 64 KiB;
# - source lines against 4,500;
# - layers: the core never includes a module; L0 (base.c) includes nothing but base.h.
# The module isolation check (a hello linking the core holds no module symbol) joins with the hello.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd); out=$root/build/lib; mkdir -p "$out"
fail=0
srcs=$(cd "$root" && find src -name '*.c' | sort)
[ -n "$srcs" ] || { echo "lib-check: no sources"; exit 1; }

build() {   # label, compiler command
  lab=$1; shift
  for s in $srcs; do
    o=$out/$lab-$(echo "$s" | tr / _ | sed 's/\.c$/.o/')
    "$@" -std=c2x -Os -fno-stack-protector -fno-stack-check -ffunction-sections -fdata-sections \
      -Wall -Wextra -Werror -c "$root/$s" -o "$o" || { echo "lib-check: $lab build failed: $s"; fail=1; continue; }
  done
  defs=$(llvm-nm --defined-only "$out/$lab"-src_*.o 2>/dev/null | awk 'NF == 3 {print $3}' | sort -u)
  for s in $srcs; do   # what the library itself defines is fine
    o=$out/$lab-$(echo "$s" | tr / _ | sed 's/\.c$/.o/'); [ -e "$o" ] || continue
    bad=$(llvm-nm -u "$o" | awk '{print $NF}' | grep -v '^__imp_' | grep -Ev '^_?(memset|memcpy|memmove)$' \
          | while read -r u; do echo "$defs" | grep -qx -- "$u" || echo "$u"; done | tr '\n' ' ' || true)
    [ -z "$bad" ] || { echo "lib-check: $lab $s needs: $bad"; fail=1; }
  done
}
build x64 x86_64-w64-mingw32-gcc -fno-tree-loop-distribute-patterns
build x86 i686-w64-mingw32-gcc -fno-tree-loop-distribute-patterns
if command -v clang >/dev/null 2>&1 && clang --target=aarch64-w64-mingw32 -E -x c /dev/null >/dev/null 2>&1; then
  inc=$(cd "$(dirname "$(x86_64-w64-mingw32-gcc -print-file-name=libkernel32.a)")/../include" && pwd)
  build arm64 clang --target=aarch64-w64-mingw32 -isystem "$inc" -fno-builtin
else echo "lib-check: arm64 NOT RUN (no clang for aarch64-w64-mingw32)"; fi

text() { t=0; for o in "$@"; do v=$(llvm-objdump -h "$o" | awk '$2 ~ /^\.text/ { print $3 }'); for h in $v; do t=$((t + $(printf '%d' "0x$h"))); done; done; echo $t; }
core=$(text "$out"/x64-src_core_*.o); all=$(text "$out"/x64-src_*.o)
echo "lib-check: .text x64 -Os: core $core B, whole $all B (budget 65536)"
for o in "$out"/x64-src_mod_*.o; do [ -e "$o" ] && echo "lib-check:   module $(basename "$o" .o | sed 's/x64-src_mod_//'): $(text "$o") B"; done
[ "$all" -le 65536 ] || { echo "lib-check: over the 64 KiB budget"; fail=1; }

lines=$(cd "$root" && find src -name '*.[ch]' -exec cat {} + | wc -l)
echo "lib-check: $lines source lines (budget 4500)"
[ "$lines" -le 4500 ] || { echo "lib-check: over 4,500 lines"; fail=1; }

if grep -n '#include *"\.\./mod/\|#include *"mod/' "$root"/src/core/*.[ch] 2>/dev/null; then echo "lib-check: the core includes a module"; fail=1; fi
inc=$(grep -h '#include' "$root/src/core/base.c" "$root/src/core/base.h" | grep -v '"base.h"' | grep -v '<stddef.h>\|<wchar.h>' || true)
[ -z "$inc" ] || { echo "lib-check: L0 includes $inc"; fail=1; }

[ $fail = 0 ] && echo "lib-check: PASS" || { echo "lib-check: FAIL"; exit 1; }
