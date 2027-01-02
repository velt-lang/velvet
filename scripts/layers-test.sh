#!/usr/bin/env bash
# scripts/layers-test.sh [file]: what layers.pl refuses and what it lets be, in a small repository of its own.
# `file`: another layers.pl to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; check=$PWD/scripts/layers.pl
[ $# = 0 ] || check=$(cd "$(dirname "$1")" && pwd)/${1##*/}
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
cd "$work" && mkdir -p docs scripts || exit 1
bad=0
cat > docs/layers.md <<'PAGE'
| # | Layer | Packages | May use |
|---|---|---|---|
| 1 | Ground | `math` `3d/ways`; later `core` | 1 |
| 2 | System | `gpu` `platform` | 1, 2 |
| 3 | Pictures | `scene` | 1 to 3, not `platform` |
| 4a | Pages | `native` | 1 to 3, 4a |
| 4b | Games | `3d/game` | 1 to 3, 4b |
| 4c | Side by side | `left` `right` | 1, `left` also `right` |
| 5 | Apps | `apps/` | all |
| T | For tests | `golden` | 1 to 4a, T |
PAGE
# <folder> <name> <what it names, "a: 1, b: 2"> [other fields]
package() { mkdir -p "$1/src" "$1/tests"; printf 'export const pkg: Package = {\n  name: "%s",\n  %s\n  dependencies: { %s },\n};\n' "$2" "${4:-}" "$3" > "$1/package.velt"; }
W='"workspace"'
# Everything as it should be; each case changes one thing of it.
fresh() {
  rm -rf packages apps
  package packages/math velvet/math ""; package packages/ways velvet/3d/ways "\"velvet/math\": $W"
  package packages/gpu velvet/gpu ""; package packages/platform velvet/platform ""; package packages/golden velvet/golden ""
  package packages/scene velvet/scene "\"velvet/gpu\": $W" 'allowNative: ["velvet/gpu"],'
  package packages/native velvet/native "\"velvet/scene\": $W" 'allowNative: ["velvet/gpu"],'
  package packages/game velvet/3d/game "\"velvet/math\": $W"; package apps/hello hello "\"velvet/native\": $W" "devDependencies: { \"velvet/golden\": $W },"
  echo 'void f(void);' > packages/gpu/src/gpu.c
  echo 'import { Vec } from "velvet/math";' | tee packages/ways/src/lib.velt > packages/game/src/lib.velt
  echo 'import { Gpu } from "velvet/gpu/device";' > packages/scene/src/lib.velt
  echo 'import { Scene } from "velvet/scene";' > packages/native/src/lib.velt
  echo '/** @jsxImportSource velvet/native */' > apps/hello/src/main.velt
  echo 'import { golden } from "velvet/golden";' > apps/hello/tests/look.velt
  package packages/left velvet/left "\"velvet/right\": $W"; package packages/right velvet/right ""; echo 'import { R } from "velvet/right";' > packages/left/src/lib.velt
  listed
}
listed() { printf '%s\n' '# The list' "$@" > scripts/layer-faults.txt; }
# <name> <exit code wanted> <what it says, a pattern; '' for nothing at all>
is() {
  perl "$check" . > out.log 2>&1; local got=$?
  if [ $got = "$2" ] && { if [ -z "$3" ]; then [ ! -s out.log ]; else grep -qE -- "$3" out.log && [ "$(wc -l < out.log)" -eq 1 ]; fi; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got, not $2"; cat out.log; bad=1; fi
  fresh
}
fresh
is "all in its place passes" 0 ''
package packages/ways velvet/3d/ways "\"velvet/math\": $W, \"velvet/gpu\": $W"; echo 'import { G } from "velvet/gpu";' >> packages/ways/src/lib.velt
is "a dependency upward is refused" 1 'packages/ways \(row 1\) uses velvet/gpu \(row 2\)'
echo 'import { G } from "velvet/math/more";' > packages/scene/src/shared.ts
is "an import in a .ts of src counts" 1 'packages/scene uses velvet/math, and its package.velt'
echo 'import { G } from "velvet/math/more";' > packages/scene/src/shared.tsx
is "and one in a .tsx" 1 'packages/scene uses velvet/math, and its package.velt'
mkdir -p packages/scene/browser; echo 'import { G } from "velvet/math/more";' > packages/scene/browser/index.ts
is "one in a page's own .ts doesn't" 0 ''
printf '%s\n' "const said = 'begins: import \"velvet/math/more\" where it starts'; const its = \"it's\";" > packages/scene/src/shared.ts
is "a package named in a sentence between ' and ' is no import" 0 ''
printf '%s\n' 'import {' '  G,' '} from "velvet/math/more";' > packages/scene/src/shared.ts
is "an import over several lines counts" 1 'packages/scene uses velvet/math, and its package.velt'
printf '%s\n' "const its = \"it's\"; const more = await import(\"velvet/math/more\"); const too = \"it's\";" > packages/scene/src/shared.ts
is "one that is asked for inside a line counts, also between two apostrophes of other texts" 1 'packages/scene uses velvet/math, and its package.velt'
package packages/ways velvet/3d/ways "\"velvet/math\": $W, \"velvet/gpu\": $W"; echo 'import { G } from "velvet/gpu";' >> packages/ways/src/lib.velt
listed 'upward packages/ways velvet/gpu: a reason'
is "a listed one is let be" 0 ''
listed 'upward packages/ways velvet/gpu: a reason'
is "one that is gone has to leave the list" 1 'is no fault any more'
listed 'upward packages/ways velvet/gpu'
is "a line without a reason is refused" 1 'not "<rule>'
package packages/game velvet/3d/game "\"velvet/math\": $W, \"velvet/native\": $W"; echo 'import { E } from "velvet/native";' >> packages/game/src/lib.velt
is "a game that uses a page is refused" 1 'packages/game \(row 4b\) uses velvet/native \(row 4a\)'
package packages/scene velvet/scene "\"velvet/gpu\": $W, \"velvet/platform\": $W"; echo 'import { W } from "velvet/platform";' >> packages/scene/src/lib.velt
is "so is what a row leaves out by name" 1 'packages/scene \(row 3\) uses velvet/platform'
package packages/math velvet/math "\"velvet/3d/ways\": $W"; echo 'import { W } from "velvet/3d/ways";' > packages/math/src/lib.velt
is "a circle is refused" 1 'a circle: velvet/3d/ways > velvet/math > velvet/3d/ways'
package packages/game velvet/3d/game "\"velvet/math\": $W, \"velvet/gpu\": $W"; printf '%s\n' '// import { G } from "velvet/gpu";' 'const t = `import { G } from "velvet/gpu";`;' >> packages/game/src/lib.velt
is "what is named and only in a comment or a text is refused" 1 'packages/game names velvet/gpu and doesn'
package packages/left velvet/left ""; echo > packages/left/src/lib.velt; package packages/right velvet/right "\"velvet/left\": $W"; echo 'import { L } from "velvet/left";' > packages/right/src/lib.velt
is "one that may use its neighbour isn't used by it" 1 'packages/right \(row 4c\) uses velvet/left \(row 4c\)'
page() { package packages/game velvet/3d/game "\"velvet/math\": $W, \"velvet/3d/ways\": $W"; package packages/ways velvet/3d/ways "\"velvet/math\": $W" 'host: {},'; }
page
is "a page for velt build --host is named and used by nobody" 0 ''
page; echo 'import { V } from "velvet/3d/ways";' >> packages/game/src/lib.velt
is "one that is imported is refused" 1 'packages/game imports velvet/3d/ways, which is a page'
echo 'import { G } from "velvet/gpu";' >> packages/game/src/lib.velt
is "so is what is used and not named" 1 "packages/game uses velvet/gpu, and its package.velt doesn't name it"
{ printf 'const t = `'; printf 'a\\n%.0s' {1..70000}; printf '`;\nimport { G } from "velvet/gpu";\n'; } >> packages/game/src/lib.velt
is "also behind a very long text" 1 "packages/game uses velvet/gpu, and its package.velt doesn't name it"
echo 'import { V } from "velvet/3d/ways";' >> packages/ways/src/lib.velt
is "a package may use itself by its name" 0 ''
package packages/scene velvet/scene "\"velvet/gpu\": $W, \"velvet/math\": $W"; echo 'import { V } from "velvet/math";' > packages/scene/tests/a.test.velt
is "what only tests use is refused where it ships" 1 'packages/scene: only tests, benches or tools use velvet/math'
package packages/scene velvet/scene "\"velvet/gpu\": $W" "devDependencies: { \"velvet/golden\": $W },"; echo 'import { g } from "velvet/golden";' > packages/scene/tests/a.test.velt
is "and is right among what tests need" 0 ''
package packages/scene velvet/scene "\"velvet/gpu\": $W, \"velvet/golden\": $W"; echo 'import { g } from "velvet/golden";' >> packages/scene/src/lib.velt
is "a package for tests in what ships is refused" 1 'packages/scene: src uses velvet/golden'
package packages/game velvet/3d/game "\"velvet/math\": $W" 'allowNative: ["velvet/math"],'
is "allowNative for one without C is refused" 1 'allowNative names velvet/math'
echo 'const at = `${root}/apps/hello/files`;' >> packages/game/src/lib.velt
is "a folder of the repository in src is refused" 1 'packages/game/src/lib.velt knows a folder'
printf '%s\n' '// apps/hello/files' 'const at = "my-apps/one /shop/apps/till";' >> packages/game/src/lib.velt; echo 'const at = "apps/hello/files";' > packages/game/tests/a.test.velt
is "in a comment, a test or another word it isn't" 0 ''
package apps/hello hello "\"velvet/native\": $W, \"velvet/golden\": $W"
is "what only an app's tests use is refused among what ships" 1 'apps/hello: only tests, benches or tools use velvet/golden'
mkdir -p apps/hello/bench; echo 'import { cut } from "../../../packages/scene/src/cut";' > apps/hello/bench/cut.velt
is "an app that takes a package's inner file is refused" 1 'apps/hello/bench/cut.velt reads what lies in another'
mkdir -p apps/hello/bench; printf '%s\n' 'import { a } from "../src/main";' 'import { b } from "./b";' 'const said = "../../packages/kit/src/k.velt:3:7: error";' > apps/hello/bench/own.velt
is "its own files, and a text that looks so, are not" 0 ''
echo 'const file = `../../apps/hello/levels/${name}`;' > packages/game/tests/a.test.velt
is "a package's test that reads an app's file is refused" 1 'packages/game/tests/a.test.velt reads what lies in another'
echo 'import { main } from "../../../apps/hello/src/main";' > packages/game/tests/a.test.velt
is "so is one that imports it" 1 'packages/game/tests/a.test.velt reads what lies in another'
package packages/game velvet/3d/game "\"velvet/math\": $W" "devDependencies: { hello: $W },"; echo 'import { main } from "hello/main";' > packages/game/tests/a.test.velt
is "and one that names it" 1 'packages/game uses hello, which is an app'
echo 'import { cut } from "../../scene/tests/cut";' > packages/game/tests/a.test.velt
is "the tests of two packages may share a file" 0 ''
package apps/hello hello "" "jsx: { importSource: \"velvet/native\" }, devDependencies: { \"velvet/native\": $W, \"velvet/golden\": $W },"; echo 'const n = 1;' > apps/hello/src/main.velt; echo 'const page = () => <view />;' >> apps/hello/tests/look.velt
is "the package of the tags is for the tests when only they have tags" 0 ''
package apps/hello hello "" "jsx: { importSource: \"velvet/native\" }, devDependencies: { \"velvet/native\": $W, \"velvet/golden\": $W },"; echo 'const page = () => <view />;' > apps/hello/src/main.velt
is "and ships when what ships has some" 1 "apps/hello uses velvet/native, and its package.velt doesn't name it but for tests"
package packages/new velvet/new ""
is "a package without a place in the table is refused" 1 'packages/new has no place in the table'
package packages/deep velvet/scene/deep ""; sed 's/| `scene` |/| `scene` `scene\/deep` |/' docs/layers.md > page; cp docs/layers.md kept; mv page docs/layers.md
echo 'import { D } from "velvet/scene/deep";' >> packages/native/src/lib.velt
is "a name that begins with another's is its own package's" 1 "packages/native uses velvet/scene/deep, and its package.velt doesn't name it"
mv kept docs/layers.md
theirs() { package apps/hello hello "\"velvet/native\": $W, \"velt/net/http/server\": { git: \"https://example.invalid/velt\", rev: \"0123abc\", path: \"packages/http-server\" }" "devDependencies: { \"velvet/golden\": $W },"; }
theirs; echo 'import { serve } from "velt/net/http/server";' > apps/hello/src/server.velt
is "a package of others that is named by an object and used is let be" 0 ''
theirs
is "one that nobody uses is refused, and what stands in its object is no name" 1 "apps/hello names velt/net/http/server and doesn't use it"
rm -r packages/platform
is "so is a place without a package" 1 'there is no package platform'
FETCHED='"velt/net/http/server": { git: "https://example.org/velt", rev: "0123abcd", path: "packages/http-server" }'
package apps/hello hello "\"velvet/native\": $W, $FETCHED" "devDependencies: { \"velvet/golden\": $W },"; echo 'import { serve } from "velt/net/http/server";' >> apps/hello/src/main.velt
is "a package that is fetched from elsewhere is named and used as any other" 0 ''
package apps/hello hello "\"velvet/native\": $W, $FETCHED" "devDependencies: { \"velvet/golden\": $W },"; echo 'import { fetch } from "velt/net/http";' >> apps/hello/src/main.velt
is "and one that is named and not used is said, by its name alone" 1 "apps/hello names velt/net/http/server and doesn't use it"
exit $bad
