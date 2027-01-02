#!/usr/bin/env bash
# web-package-test.sh <package>: runs package tests through the browser stand-in.
set -uo pipefail
[ "$#" = 1 ] || { echo "usage: scripts/web-package-test.sh <package>" >&2; exit 2; }
package=$1
here=$(cd "$(dirname "$0")/.." && pwd)
source "$here/scripts/env.sh"
source_dir="${WEB_PACKAGE_TEST_ROOT:-$here/packages}/$package"
[ -d "$source_dir/tests" ] || { echo "web-package-test: no tests for $package" >&2; exit 2; }
# (By its real path: a Mac's lies behind a link, through which the files of a workspace don't build, velt #8124.)
tmp=$(mktemp -d) || exit 1
# (Before the cd: with nothing in it that stays where it is, and this folder would be deleted at the end.)
[ -n "$tmp" ] && [ -d "$tmp" ] || { echo "web-package-test: there is no new folder to work in" >&2; exit 1; }
tmp=$(cd "$tmp" && pwd -P) || exit 1
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/packages" "$tmp/scripts/web"
# (With the packages of ours that it names, and those that they name.)
bring() {
  [ -d "$tmp/packages/$1" ] || [ ! -d "$2" ] && return
  cp -R "$2" "$tmp/packages/$1"
  local other
  for other in $(grep -o '"velvet/[a-z0-9/-]*": "workspace"' "$2/package.velt" 2>/dev/null | cut -d'"' -f2); do
    other=$(dirname "$(grep -lxF "  name: \"$other\"," "$here"/packages/*/package.velt)")
    bring "${other##*/}" "$other"
  done
}
bring "$package" "$source_dir"
cp "$here/scripts/web/test.velt" "$tmp/scripts/web/test.velt"
# (The version of all packages stands there, and each of them only says so.)
perl -0pe 's|\bmembers: \[[^\]]*\]|members: ["packages/*"]|' "$here/velt.workspace.velt" > "$tmp/velt.workspace.velt"
if [ "${WEB_BROWSER_TEST:-0}" = 1 ]; then
  # (Those of this package: native-router-way.test.velt is native-router's, and not native's.)
  for file in "$here/scripts/web/$package-"*.velt; do
    rest=${file##*/}; rest=${rest#"$package-"}
    [ -d "$here/packages/$package-${rest%%-*}" ] || cp "$file" "$tmp/packages/$package/tests/"
  done
  # (Files of an app, for tests that read some; or else what lies in folders beside the package's tests.)
  app="$here/scripts/web/$package-app"
  if [ ! -d "$app" ]; then
    app="$tmp/app"; mkdir -p "$app/assets"
    find "$source_dir/tests" -mindepth 1 -maxdepth 1 -type d -exec cp -R {} "$app/assets/" \;
  fi
  export VELVET_WEB_ASSETS="$app"
fi
while IFS= read -r -d '' source; do
  rewritten="$source.rewritten"
  sed 's|"\./src/native\.velt"|"./src/native_web.velt"|g; s|"\./native"|"./native_web"|g; s|"\.\./src/native"|"../src/native_web"|g; s|"velt/test"|"../../../scripts/web/test"|g' "$source" > "$rewritten"
  mv "$rewritten" "$source"
done < <(find "$tmp/packages/$package" -name '*.velt' -print0)
passed=0
failed=0
left=0
needs_gpu=0
grep -rq 'declare host("velvet:gpu")' "$tmp/packages/$package" && needs_gpu=1
left_file="${WEB_LEFT_OUT:-$here/scripts/web/left-out.txt}"
listed_reason() {
  awk -F'|' -v wanted="$1" '{ key = $1; sub(/^[[:space:]]+/, "", key); sub(/[[:space:]]+$/, "", key); if (key == wanted) { sub(/^[[:space:]]+/, "", $2); sub(/[[:space:]]+$/, "", $2); print $2; exit } }' "$left_file" 2>/dev/null
}
test_files=${WEB_TEST_FILES:-*.test.velt}
for source in "$tmp/packages/$package/tests/"$test_files; do
  name=${source##*/}
  [ -f "$source" ] || { echo "web-package-test: no tests matched $test_files" >&2; exit 2; }
  listed=$(listed_reason "packages/$package/tests/$name")
  rewritten="$source.rewritten"
  sed 's|"velt/test"|"../../../scripts/web/test"|' "$source" > "$rewritten"
  mv "$rewritten" "$source"
  printf '\nimport { run } from "../../../scripts/web/test";\n\nasync function main() {\n  await run();\n}\n\nmain();\n' >> "$source"
  export VELVET_WEB_NO_LIST=0; [[ $name != *no-list* ]] || VELVET_WEB_NO_LIST=1
  export VELVET_WEB_VARIANT=; case $name in *-variant.*) VELVET_WEB_VARIANT=staging ;; *-variant-wrong.*) VELVET_WEB_VARIANT="my copy" ;; *-allows-old.* | *-allows-all.*) VELVET_WEB_VARIANT=dev ;; *-allows-typo.*) VELVET_WEB_VARIANT=staging ;; esac
  export VELVET_WEB_ALLOWS=; case $name in *-variant.*) VELVET_WEB_ALLOWS="camera photos" ;; *-allows-typo.*) VELVET_WEB_ALLOWS="camera microphne" ;; *-allows-all.*) VELVET_WEB_ALLOWS="*" ;; esac
  export VELVET_WEB_LEAVE=0; [[ $name != *-leave.* ]] || VELVET_WEB_LEAVE=1
  if [ "$needs_gpu" = 1 ]; then
    output=$(VELVET_TEST_RESULT=1 VELVET_WEB_GPU=1 BROWSER="${BROWSER:-}" "$here/scripts/web-test.sh" "$source" 2>&1)
  else
    output=$(VELVET_TEST_RESULT=1 BROWSER="${BROWSER:-}" "$here/scripts/web-test.sh" "$source" 2>&1)
  fi
  status=$?
  echo "$output"
  if [ "$status" = 0 ]; then
    if [ -n "$listed" ]; then
      echo "FAIL $name: listed left out but ran"
      failed=$((failed + 1))
      continue
    fi
    result=$(grep -E 'test result: ' <<<"$output" | tail -1)
    if [ -z "$result" ]; then
      echo "FAIL $name: no test result"
      failed=$((failed + 1))
    else
      out=$(sed -n 's/.*test result: .*; \([0-9][0-9]*\) left out.*/\1/p' <<<"$result")
      left=$((left + ${out:-0}))
      # (Chromium can do all that our tests ask for: one that is left out there has looked wrongly.)
      case ${BROWSER:-} in
        firefox | webkit) ;;
        *) [ -z "$out" ] || { echo "FAIL $name: left out in Chromium"; failed=$((failed + 1)); } ;;
      esac
      passed=$((passed + $(sed -n 's/.*test result: \([0-9][0-9]*\) passed; .*/\1/p' <<<"$result")))
      failed=$((failed + $(sed -n 's/.*test result: [0-9][0-9]* passed; \([0-9][0-9]*\) failed.*/\1/p' <<<"$result")))
    fi
  else
    if [ -n "$listed" ]; then
      echo "LEFT OUT $name: $listed"
      left=$((left + 1))
    else
      echo "FAIL $name: no test result"
      failed=$((failed + 1))
    fi
  fi
done
echo "web package $package: $passed passed; $failed failed; $left left out"
[ "$failed" = 0 ]
