#!/bin/sh
# Host tests (L0-L2, platform-free), the library checks, and the hello's build and isolation check. Binaries go to build/tests/.
# -fshort-wchar: wchar_t is UTF-16 as on Windows; tests use no libc wide-string function.
# usage: sh tests/run.sh
set -eu
root=$(cd "$(dirname "$0")/.." && pwd); out=$root/build/tests; mkdir -p "$out"
fail=0
for t in "$root"/tests/test_*.c; do
  n=$(basename "$t" .c)
  srcs=$(sed -n 's|^/\* uses: \(.*\) \*/$|\1|p' "$t")
  set --; for s in $srcs; do set -- "$@" "$root/$s"; done
  if ! cc -std=c2x -fshort-wchar -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
        -o "$out/$n" "$t" "$@" -lm; then echo "$n: BUILD FAILED"; fail=1; continue; fi
  "$out/$n" || fail=1
done
# The palettes against their source table, where both are here (the generator is internal).
[ -f "$root/ops/scripts/gen-palettes.py" ] && { python3 "$root/ops/scripts/gen-palettes.py" --check || fail=1; }
sh "$root/tests/lib-check.sh" || fail=1
sh "$root/tests/win/build.sh" || fail=1
[ $fail = 0 ] && echo "tests: PASS" || { echo "tests: FAIL"; exit 1; }
