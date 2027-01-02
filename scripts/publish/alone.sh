#!/usr/bin/env bash
# scripts/publish/alone.sh <package>: one package of publish-rehearsal.sh, which gives $ROOT, $TOP and $VELT_REGISTRY: its README.md's commands and first
# example in an empty folder, with a home of velt's of its own, in which nothing lies yet.
set -euo pipefail
[[ $VELT_REGISTRY =~ ^http://127\.0\.0\.1:[0-9]+$ ]] || { echo "alone: $VELT_REGISTRY isn't this machine" >&2; exit 2; }
name=$1 folder=''
for file in "$TOP"/source/packages/*/package.velt; do ! grep -qx "  name: \"$name\"," "$file" || folder=$(dirname "$file"); done
[ -n "$folder" ] || { echo "FAIL $name: no such package" >&2; exit 1; }
own=$TOP/alone/$(basename "$folder") said=$TOP/said/alone-$(basename "$folder").txt
mkdir "$own" "$own/home" "$own/app"
export VELT_HOME=$own/home
perl "$ROOT/scripts/publish/first-example.pl" "$folder" "$own/app" > "$own/commands" 2> "$said" || { echo "FAIL $name alone: $(cat "$said")" >&2; exit 1; }
cd "$own/app"
while read -r -a command; do
  echo "velt ${command[*]}" >> "$said"
  if ! "$ROOT/scripts/limit.pl" "${LIMIT:-900}" velt "${command[@]}" > "$own/out" 2> "$own/err" < /dev/null; then
    cat "$own/out" "$own/err" >> "$said"
    echo "FAIL $name alone: velt ${command[*]} ($said)" >&2; cat "$own/out" "$own/err" | head -n 20 | cut -c1-300 >&2; exit 1
  fi
  cat "$own/out" "$own/err" >> "$said"
done < "$own/commands"
# (What it prints: the last command's, compared with what README.md says.)
if [ -e prints.txt ] && ! diff prints.txt <(tr -d '\r' < "$own/out") > "$own/differs"; then
  echo "FAIL $name alone: its example prints something else than its README.md says" >&2; head -n 10 "$own/differs" >&2; exit 1
fi
echo "ok   $name alone: $(tail -n 1 "$own/commands")"
# (The library of the card alone is some 30 MB in each.)
rm -rf "${own:?}/home" "${own:?}/app/target"
