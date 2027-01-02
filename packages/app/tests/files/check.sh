#!/usr/bin/env bash
# packages/app/tests/files/check.sh: the types of app.config.velt keep what they promise, for files that name the package as an app does:
# every file in right/ compiles, and every one in wrong/ is refused with the compiler's own words for it, which its first line has.
cd "$(dirname "$0")" || exit 1
bad=0
for f in right/*.velt; do
  out=$(velt check "$f" 2>&1) || { echo "$f doesn't compile"; head -5 <<< "$out"; bad=1; }
done
for f in wrong/*.velt; do
  why=$(sed -n '1s,^// refused: ,,p' "$f")
  if out=$(velt check "$f" 2>&1); then echo "$f compiles, and must not"; bad=1
  elif [ -z "$why" ] || ! grep -qF -- "$why" <<< "$out"; then echo "$f isn't refused with: $why"; head -5 <<< "$out"; bad=1; fi
done
# An app's program: the variant's name by the environment, by the packer's file before that, and nothing of the reader or the plan in it.
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
if ! velt build program.velt -o "$work/program" > "$work/build.log" 2>&1 || [ ! -x "$work/program" ]; then echo "program.velt doesn't build"; head -5 "$work/build.log"; exit 1; fi
is() { local got; got=$(env "$2" "$work/program" 2>&1); [ "$got" = "$3" ] || { echo "appVariant() $1: $got, and not $3"; bad=1; }; }
is "by itself" VELVET_VARIANT= dev
is "with the environment's" VELVET_VARIANT=staging staging
echo store > "$work/velvet-variant"
is "with the packer's file, whatever the environment says" VELVET_VARIANT=staging store
# As a packed app on Linux has it: the packer's file among the app's files, and the program started from another folder.
mkdir -p "$work/packed/bin" "$work/packed/share"; cp "$work/program" "$work/packed/bin/"; echo staging > "$work/packed/share/velvet-variant"
got=$(cd / && VELVET_VARIANT=dev "$work/packed/bin/program" 2>&1)
[ "$got" = staging ] || { echo "appVariant() of a packed app, started elsewhere: $got, and not staging"; bad=1; }
# (1 alone says that none of them is there: 0 found one, and anything else couldn't read the program.)
grep -qE "read as data|Check the spelling|Nothing stops it" "$work/program"; found=$?
[ $found = 1 ] || { echo "an app's program has the reader or the plan in it, or can't be searched (grep: $found)"; bad=1; }
exit $bad
