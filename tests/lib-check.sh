#!/bin/sh
# Library checks (RFC-0001 section 10), run by tests/run.sh:
# - builds every source file under H6's flags (U9) for x64 and x86 (gcc) and arm64 (clang, if
#   present) and fails on any undefined symbol other than the library's own, Win32 imports and
#   memset/memcpy/memmove;
# - .text budgets (1-C, x64 -Os): core <= 56 KiB (57344 B), each module <= 6 KiB (6144 B),
#   RubraKey set (core + capture/keys/hook/uia) <= 68 KiB (69632 B); whole .text reported;
# - core source lines (src/slit_gui.h up to its first module + src/core/*.[ch]) <= 4200 (whole lines reported);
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

text() { t=0; for o in "$@"; do [ -e "$o" ] || continue; v=$(llvm-objdump -h "$o" | awk '$2 ~ /^\.text/ { print $3 }'); for h in $v; do t=$((t + $(printf '%d' "0x$h"))); done; done; echo $t; }
core=$(text "$out"/x64-src_core_*.o); all=$(text "$out"/x64-src_*.o)
rk_objs=""
for o in "$out"/x64-src_core_*.o "$out/x64-src_mod_capture.o" "$out/x64-src_mod_keys.o" "$out/x64-src_mod_hook.o" "$out/x64-src_mod_uia.o"; do
  [ -e "$o" ] && rk_objs="$rk_objs $o"
done
# shellcheck disable=SC2086
rk_set=$(text $rk_objs)
echo "lib-check: .text x64 -Os: core $core B (budget 57344), rubrakey-set $rk_set B (budget 69632), whole $all B"
[ "$core" -le 57344 ] || { echo "lib-check: core over the 56 KiB budget"; fail=1; }
[ "$rk_set" -le 69632 ] || { echo "lib-check: rubrakey set over the 68 KiB budget"; fail=1; }
for o in "$out"/x64-src_mod_*.o; do
  [ -e "$o" ] || continue
  mt=$(text "$o"); mn=$(basename "$o" .o | sed 's/x64-src_mod_//')
  echo "lib-check:   module $mn: $mt B (budget 6144)"
  [ "$mt" -le 6144 ] || { echo "lib-check: module $mn over the 6 KiB budget"; fail=1; }
done

core_lines=$(cd "$root" && { sed '/^\/\* ---- [a-z]* module (/,$d' src/slit_gui.h; cat src/core/*.[ch]; } | wc -l)
lines=$(cd "$root" && find src -name '*.[ch]' -exec cat {} + | wc -l)
echo "lib-check: $core_lines core lines (budget 4200), $lines total lines"
[ "$core_lines" -le 4200 ] || { echo "lib-check: core over 4,200 lines"; fail=1; }

# System DLLs by name only from System32: a bare name would take a file beside the program (RFC-0005 A12).
if grep -nE 'LoadLibrary(A|W)? *\(|LoadLibraryEx' "$root"/src/core/*.[ch] "$root"/src/mod/*.[ch] | grep -v 'LoadLibraryExW(.*NULL, LOAD_LIBRARY_SEARCH_SYSTEM32)'; then echo "lib-check: a DLL not taken from System32"; fail=1; fi
if grep -n '#include *"\.\./mod/\|#include *"mod/' "$root"/src/core/*.[ch] 2>/dev/null; then echo "lib-check: the core includes a module"; fail=1; fi
inc=$(grep -h '#include' "$root/src/core/base.c" "$root/src/core/base.h" | grep -v '"base.h"' | grep -v '<stddef.h>\|<wchar.h>' || true)
[ -z "$inc" ] || { echo "lib-check: L0 includes $inc"; fail=1; }

[ $fail = 0 ] && echo "lib-check: PASS" || { echo "lib-check: FAIL"; exit 1; }
