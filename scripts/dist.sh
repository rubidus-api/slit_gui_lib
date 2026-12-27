#!/bin/sh
# Builds and packages a preview for Windows x64 into dist/ (build/dist/ is the staging area):
#   include/slit_gui.h, lib/libslit.a (the core, one object per source, H6 flags),
#   examples/ (the sources, their expected event logs, and the built .exe files), README, LICENSE.
# usage: sh scripts/dist.sh [version]      (default: the VERSION file)
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
ver=${1:-$(cat "$root/VERSION")}
name=slit_gui-$ver-win-x64
build=${BUILD_DIR:-$root/build}; stage=$build/dist/$name; dist=${DIST_DIR:-$root/dist}
sh "$root/tests/win/build.sh" >/dev/null           # the examples, with the import and isolation checks
rm -rf "$stage"; mkdir -p "$stage/include" "$stage/lib" "$stage/examples/expected" "$dist"
cp "$root/src/slit_gui.h" "$stage/include/"
mod_objs=""
for o in "$build"/win/obj/src_mod_*.o; do
  [ -e "$o" ] || continue
  [ "$(basename "$o")" = "src_mod_probe.o" ] && continue
  mod_objs="$mod_objs $o"
done
# shellcheck disable=SC2086
x86_64-w64-mingw32-ar rcs "$stage/lib/libslit.a" "$build"/win/obj/src_core_*.o $mod_objs   # no probe module
cp "$root"/examples/*.c "$root"/examples/*.h "$root"/examples/*.rc "$root"/examples/*.manifest "$root/examples/README.md" "$stage/examples/"
cp "$root"/examples/expected/*.txt "$stage/examples/expected/"
for e in "$root"/examples/*.c; do n=$(basename "$e" .c); [ "$n" = nocrt ] || cp "$build/win/$n.exe" "$stage/examples/"; done
mkdir -p "$stage/resources"; cp "$root/resources/slit_gui.ico" "$stage/resources/"      # for examples/pictures.rc
cp "$root/LICENSE" "$root/THIRD-PARTY.md" "$stage/"
sed "s/@VERSION@/$ver/" "$root/scripts/dist-readme.txt" > "$stage/README.txt"
for n in $(ls "$root/examples" | sed -n 's/\.c$/.exe/p' | grep -v '^nocrt') $(ls "$root/src/mod" | sed -n 's/\.c$//p' | grep -v '^probe$'); do
  grep -q "^  $n " "$stage/README.txt" || { echo "dist: FAIL, scripts/dist-readme.txt does not name $n" >&2; exit 1; }
done
# the examples include ../src/slit_gui.h in the source tree; in the package it is ../include
sed -i 's|#include "../src/slit_gui.h"|#include "../include/slit_gui.h"|' "$stage/examples/drive.h"
rm -f "$dist/$name.zip"; rm -rf "$dist/$name"
(cd "$build/dist" && zip -qr "$dist/$name.zip" "$name")
cp -r "$stage" "$dist/$name"
echo "dist: $dist/$name.zip ($(wc -c < "$dist/$name.zip") bytes), $(ls "$stage/examples"/*.exe | wc -l) examples"
