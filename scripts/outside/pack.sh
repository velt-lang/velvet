#!/usr/bin/env bash
# scripts/outside/pack.sh <new folder>: that an app which has Velvet from a registry alone, and nothing of this repository, is packed by
# `velt pack`. It publishes what Hello needs to a registry in the folder, lays Hello out beside it as anybody's app, and looks at what
# the command makes there, and at what it refuses. Linux, and a Velt that starts a package's commands and has its own linker (a coming
# one). It builds two releases: some minutes. The folder stays, to be looked at.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
[ $# = 1 ] && [ ! -e "$1" ] || { echo "usage: scripts/outside/pack.sh <new folder>" >&2; exit 2; }
mkdir "$1"; top=$(cd "$1" && pwd)
export VELT_REGISTRY="$top/registry" VELT_HOME="$top/home"
mkdir "$VELT_REGISTRY" "$VELT_HOME" "$top/publish" "$top/said"
version=$(sed -n 's/^  version: "\([^"]*\)",$/\1/p' "$root/velt.workspace.velt")
bad=0
step() {
  local log="$top/said/$1.txt"; shift
  "$@" > "$log" 2>&1 || { echo "FAIL ${log##*/}:"; tail -n 20 "$log"; exit 1; }
}
# is <name> <command …>: whether it goes well.
is() { local name=$1; shift; if "$@" > /dev/null 2>&1; then echo "ok   $name"; else echo "FAIL $name"; bad=1; fi; }

# As `velt publish --workspace` sends them out: with the workspace's licences where a package has none.
for name in reactive core threads wasm app gpu layout a11y platform text scene native; do
  to=$top/publish/$name; mkdir "$to"
  (cd "$root/packages/$name" && git ls-files -z -- package.velt src native 'LICEN*' 'NOTICE*' 'COPYING*' | tar --null -T - -cf -) | tar -xf - -C "$to"
  compgen -G "$to/LICEN*" > /dev/null || cp "$root/LICENSE-MIT" "$root/LICENSE-APACHE" "$to/"
  sed -i -e "s/\"workspace\"/\"$version\"/g" -e '/^  devDependencies: {.*},$/d' -e 's/^    targets: \[.*\],$/    targets: ["x86_64-unknown-linux-gnu"],/' "$to/package.velt"
  (cd "$to"; step "install-$name" velt install; step "publish-$name" velt publish)
done
echo "ok   Velvet's packages are published"
# One of somebody else's that brings a file, and nothing but that.
chimes=$top/publish/chimes; mkdir -p "$chimes/src/assets/sounds"; echo ding > "$chimes/src/assets/sounds/tap.txt"; echo no > "$chimes/src/assets/.draft"
echo 'export const NAME = "acme/chimes";' > "$chimes/src/lib.velt"; echo "The chimes' licence" > "$chimes/LICENSE"
printf '%s\n' 'import type { Package } from "velt/package";' 'export const pkg: Package = { name: "acme/chimes", version: "1.0.0" };' > "$chimes/package.velt"
(cd "$chimes"; step publish-chimes velt publish)

app=$top/hello; mkdir "$app"
(cd "$root/apps/hello" && git ls-files -z -- package.velt app.config.velt icon.png src | tar --null -T - -cf -) | tar -xf - -C "$app"
# (The type of app.config.velt and the command are all it has of velvet/app: no package for its tests.)
perl -0pi -e 's/  devDependencies: \{.*?\},\n/  devDependencies: { "velvet\/app": "^'"$version"'" },\n/s' "$app/package.velt"
perl -0pi -e 's/\n  dependencies: \{/\n  dependencies: { "acme\/chimes": "^1.0.0",/' "$app/package.velt"
echo "mine alone" > "$app/notes.txt"; mkdir "$app/assets"; echo level > "$app/assets/one.level"; echo no > "$app/assets/.hidden"
cd "$app"
step install velt install
step plan velt pack --plan
is "the plan is whole, with the app's folder as the project" grep -q "^project  $app$" "$top/said/plan.txt"
is "and says what a package brings" grep -q "^files    1 file, 5 bytes, from hello -> acme/chimes$" "$top/said/plan.txt"
step pack env -C "$app/src" velt pack
archive=$app/target/linux/store/Hello-0.1.0-linux-x86_64.tar.gz
is "velt pack makes the archive, started from a folder below" [ -f "$archive" ]
mkdir "$top/out"; tar -xzf "$archive" -C "$top/out"; made=$top/out/Hello-0.1.0-linux-x86_64
(cd "$made" && find . -type f | sort | tr '\n' ' ') > "$top/said/files.txt"
is "with the app's files and no other" grep -qx './bin/hello ./install.sh ./share/LICENCES.txt ./share/assets/one.level ./share/hello.desktop ./share/hello.png ./share/package-assets/acme.chimes/sounds/tap.txt ./share/velvet-variant ' "$top/said/files.txt"
grep -A1 '^=\{80\}$' "$made/share/LICENCES.txt" | grep -v '^[=-]' | tr '\n' '|' > "$top/said/licences.txt" || true
is "each licence is in it once: $(cat "$top/said/licences.txt")" grep -qx "Velvet|Velt|wgpu-native|Wayland's protocols|acme/chimes, LICENSE|" "$top/said/licences.txt"
cp "$archive" "$top/first.tar.gz"
step again velt tool velvet/app pack linux
is "velt tool velvet/app pack makes the same, byte for byte" cmp "$archive" "$top/first.tar.gz"
code=0; velt pack andriod > "$top/said/wrong.txt" 2>&1 || code=$?
is "a wrong word ends with 2, and a sentence" [ "$code $(cat "$top/said/wrong.txt")" = "2 Unknown system andriod. Try android. See velt pack --help." ]

# A program that holds the folder it was made in is refused, and what was made before stays.
main=$(ls src/main.*)
printf '\nconsole.log(import.meta.filename);\n' >> "$main"
code=0; velt pack > "$top/said/path.txt" 2>&1 || code=$?
is "a program that names the app's folder is refused" [ "$code" = 1 ]
is "with the kind of folder, and not the folder" grep -q "^bin/hello names the project's folder of this machine" "$top/said/path.txt"
is "and the archive of before is as it was" cmp "$archive" "$top/first.tar.gz"
echo "$archive"
exit $bad
