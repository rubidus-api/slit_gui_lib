#!/bin/sh
# Host tests (L0-L2, platform-free), the library checks, and the hello's build and isolation check. Binaries go to build/tests/.
# -fshort-wchar: wchar_t is UTF-16 as on Windows; tests use no libc wide-string function.
# usage: sh tests/run.sh
set -eu
root=$(cd "$(dirname "$0")/.." && pwd); out=$root/build/tests; mkdir -p "$out"
fail=0
one() {   # test source: builds and runs it
  n=$(basename "$1" .c); srcs=$(sed -n 's|^/\* uses: \(.*\) \*/$|\1|p' "$1")
  set -- "$1"; for s in $srcs; do set -- "$@" "$root/$s"; done
  cc -std=c2x -fshort-wchar -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
     -I "$root/tests/host" -o "$out/$n" "$@" -lm || { echo "$n: BUILD FAILED"; return 1; }
  "$out/$n"
}
if [ "${1:-}" = --one ]; then one "$2"; exit; fi
rm -f "$out"/test_*.ok
ls "$root"/tests/test_*.c | xargs -P 4 -I{} sh -c 'n=$(basename "$2" .c); sh "$1" --one "$2" > "$3/$n.log" 2>&1 && : > "$3/$n.ok"' _ "$root/tests/run.sh" {} "$out" || true
for t in "$root"/tests/test_*.c; do n=$(basename "$t" .c); cat "$out/$n.log"; [ -e "$out/$n.ok" ] || { echo "$n: FAILED"; fail=1; }; done
# The palettes against their source table, where both are here (the generator is internal).
[ -f "$root/ops/scripts/gen-palettes.py" ] && { python3 "$root/ops/scripts/gen-palettes.py" --check || fail=1; }
# Independent builds, side by side; their output in order.
sh "$root/tests/lib-check.sh" > "$out/lib-check.log" 2>&1 & a=$!
sh "$root/tests/win/build.sh" > "$out/build-x64.log" 2>&1 & b=$!
ARCH=x86 sh "$root/tests/win/build.sh" > "$out/build-x86.log" 2>&1 & c=$!
wait $a || fail=1; cat "$out/lib-check.log"
wait $b || fail=1; cat "$out/build-x64.log"
wait $c || fail=1; cat "$out/build-x86.log"
[ $fail = 0 ] && echo "tests: PASS" || { echo "tests: FAIL"; exit 1; }
