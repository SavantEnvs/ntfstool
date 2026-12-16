#!/bin/sh
# compile1.sh <cxx> <flags> <source> <object>: recompile <object> when <source> or any header in
# Sources/ or mayhem/ (shim, harness) is newer, or when the flags changed.
cxx="$1"; flags="$2"; src="$3"; obj="$4"
stamp="$obj.flags"
if [ -f "$obj" ] && [ -f "$stamp" ] && [ "$(cat "$stamp")" = "$flags" ] && [ "$obj" -nt "$src" ] \
   && [ -z "$(find Sources mayhem/compat -name '*.h' -newer "$obj" -print -quit)" ]; then
  exit 0
fi
# shellcheck disable=SC2086
$cxx $flags -c "$src" -o "$obj"
printf '%s' "$flags" > "$stamp"
