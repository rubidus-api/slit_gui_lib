#!/bin/sh
# Builds the library as a static archive (one object per source, H6 flags) and every example in
# examples/ against it without a C runtime, for x64 (T007). For each example: the imports must be
# kernel32, user32, gdi32 and advapi32 only, and the module isolation check holds: the link map
# holds exactly the src/mod/ modules the example calls (a probe module in the archive must stay out).
# usage: sh tests/win/build.sh            -> build/win/libslit.a, build/win/<example>.exe
#        ARCH=x86 sh tests/win/build.sh   -> the same for 32-bit Windows, in build/win-x86/
set -eu
root=$(cd "$(dirname "$0")/../.." && pwd); out=${BUILD_DIR:-$root/build}/win
case ${ARCH:-x64} in
  x64) pre=x86_64-w64-mingw32; entry=start ;;
  x86) pre=i686-w64-mingw32; entry=_start; out=$out-x86 ;;      # C names have a leading _ there
  *) echo "build: ARCH is x64 or x86"; exit 2 ;;
esac
mkdir -p "$out/obj"; cc=$pre-gcc
flags="-std=c2x -Os -fno-stack-protector -fno-stack-check -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns -Wall -Wextra -Werror"
rm -f "$out"/obj/*.o "$out/libslit.a" "$out"/*.exe "$out"/*.map
for s in $(cd "$root" && find src -name '*.c' | sort); do
  $cc $flags -c "$root/$s" -o "$out/obj/$(echo "$s" | tr / _ | sed 's/\.c$/.o/')"
done
echo 'int slit__probe_module(void) { return 42; }' | $cc $flags -x c -c - -o "$out/obj/src_mod_probe.o"
$pre-ar rcs "$out/libslit.a" "$out"/obj/*.o
$cc $flags -c "$root/examples/nocrt.c" -o "$out/nocrt.o"
fail=0
for e in "$root"/examples/*.c; do
  n=$(basename "$e" .c); [ "$n" = nocrt ] && continue
  $cc $flags -c "$e" -o "$out/$n.o"
  res=""                                     # an example's own resources (a manifest)
  [ -f "$root/examples/$n.rc" ] && { res="$out/$n.res.o"; $pre-windres -I "$root/examples" "$root/examples/$n.rc" "$res"; }
  $cc -nostdlib -e $entry -Wl,--subsystem,windows -Wl,--gc-sections -Wl,-Map,"$out/$n.map" -s \
    -o "$out/$n.exe" "$out/$n.o" $res "$out/nocrt.o" "$out/libslit.a" -lkernel32 -luser32 -lgdi32 -ladvapi32
  imports=$($pre-objdump -p "$out/$n.exe" | sed -n 's/^\s*DLL Name: //p' | tr '\n' ' ')
  bad=""; for d in $imports; do case $(echo "$d" | tr A-Z a-z) in kernel32.dll|user32.dll|gdi32.dll|advapi32.dll) ;; *) bad="$bad $d" ;; esac; done
  iso=PASS
  grep -q 'src_mod_probe' "$out/$n.map" && iso=FAIL
  want=""                                    # the modules this example calls, and only those
  grep -qE 'slit_gui_(create|attach|ask|message|confirm)|ex_run' "$e" && want="$want uia"     # screen readers: with every window
  grep -qE 'slit_gui_capture|slit_gui_key_name' "$e" && want="$want capture"
  grep -qE 'slit_gui_feed_char|slit_gui_feed_key' "$e" && want="$want keys"
  grep -qE 'slit_gui_hook_nav' "$e" && want="$want hook"
  grep -qE 'slit_gui_native_attach|slit_gui_native_look_now' "$e" && want="$want native"
  grep -qE 'slit_gui_(ask|message|confirm)' "$e" && want="$want dialogs"      # the choosers use it too
  grep -qE 'slit_gui_ask_color' "$e" && want="$want color"
  grep -qE 'slit_gui_ask_font' "$e" && want="$want font"
  grep -qE 'slit_gui_put_picture' "$e" && want="$want picture"
  grep -qE 'slit_gui_values_' "$e" && want="$want values"
  for m in $want; do grep -q "src_mod_$m" "$out/$n.map" || iso=FAIL; done
  for m in $(grep -o 'src_mod_[a-z0-9]*' "$out/$n.map" | sort -u | sed 's/src_mod_//'); do
    case " $want " in *" $m "*) ;; *) iso=FAIL ;; esac
  done
  echo "example $n (${ARCH:-x64}): $(wc -c < "$out/$n.exe") bytes; imports: $imports; isolation: $iso${bad:+; bad imports:$bad}"
  [ "$iso" = PASS ] && [ -z "$bad" ] || fail=1
done
# A program that says so does without the screen reader module.
$cc $flags -DSLIT_GUI_NO_UIA -c "$root/examples/settings.c" -o "$out/no_uia.o"
$cc -nostdlib -e $entry -Wl,--subsystem,windows -Wl,--gc-sections -Wl,-Map,"$out/no_uia.map" -s \
  -o "$out/no_uia.exe" "$out/no_uia.o" "$out/nocrt.o" "$out/libslit.a" -lkernel32 -luser32 -lgdi32 -ladvapi32
if grep -q 'src_mod_' "$out/no_uia.map"; then echo "SLIT_GUI_NO_UIA (${ARCH:-x64}): FAIL, a module is linked"; fail=1
else echo "SLIT_GUI_NO_UIA (${ARCH:-x64}): $(wc -c < "$out/no_uia.exe") bytes; no module: PASS"; fi
exit $fail
