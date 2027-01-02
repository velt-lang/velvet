#!/usr/bin/env bash
# scripts/publish-rehearsal-test.sh: what publish-rehearsal.sh looks at is noticed when it is wrong: another registry than this machine's, an archive with what
# doesn't belong in it or without what does, a README.md that leaves something out, and a package that stayed at the old version. With a made-up
# registry and a made-up velt: nothing is built.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
# (Everything below is written and deleted in this folder: without one nothing goes on, and no path that is deleted can begin at the root.)
tmp=$(mktemp -d) && [ -n "$tmp" ] && [ -d "$tmp" ] && [ -z "$(ls -A "$tmp")" ] || { echo "publish-rehearsal-test: there is no new folder to work in" >&2; exit 1; }
readonly tmp
serving='' releasing=''
trap '[ -z "$serving" ] || kill "$serving" 2> /dev/null; [ -z "$releasing" ] || kill "$releasing" 2> /dev/null; rm -rf "${tmp:?}"' EXIT
bad() { echo "publish-rehearsal-test: $*" >&2; exit 1; }

# 0. Without a new folder neither script goes on, and neither deletes anything. `rm` only writes down here what it was given: should that fail, nothing is lost.
mkdir "$tmp/without"
printf '#!/bin/sh\necho "$@" >> "%s/deleted"\n' "$tmp" > "$tmp/without/rm"; chmod +x "$tmp/without/rm"
for made in 'exit 1' 'exit 0' 'echo /nowhere/at/all' "echo $tmp"; do
  printf '#!/bin/sh\n%s\n' "$made" > "$tmp/without/mktemp"; chmod +x "$tmp/without/mktemp"
  for script in publish-rehearsal-test publish-rehearsal; do
    env -u VELT_REGISTRY PATH="$tmp/without:$PATH" "$here/$script.sh" > "$tmp/said" 2>&1 && bad "$script goes on with a mktemp that says: $made"
    grep -q 'there is no new folder to work in' "$tmp/said" || bad "$script stops for another reason: $(head -c 300 "$tmp/said")"
    [ ! -e "$tmp/deleted" ] || bad "$script deletes without a folder of its own: $(cat "$tmp/deleted")"
  done
done

# 1. Another address: nothing of velt's is called.
mkdir "$tmp/tools"
printf '#!/bin/sh\necho "$@" >> "%s/called"\n' "$tmp" > "$tmp/tools/velt"; chmod +x "$tmp/tools/velt"
for address in https://registry.veltpm.com http://registry.example.com:8091 http://localhost:8091 http://127.0.0.1.example.com:80 http://127.0.0.1:80@example.com /some/folder; do
  PATH="$tmp/tools:$PATH" VELT_REGISTRY=$address "$here/publish-rehearsal.sh" "$tmp/other" > "$tmp/said" 2>&1 && bad "it takes $address"
  grep -q "isn't this machine" "$tmp/said" || bad "$address is refused for another reason: $(head -c 300 "$tmp/said")"
  [ ! -e "$tmp/called" ] && [ ! -e "$tmp/other" ] || bad "something was done before $address was refused"
done

# The registry doesn't start (its port is another's), never says an address, or says another one: nothing is published. When it runs, both publishes go to the address
# that it said, with a home of this run's own, which isn't the user's. (The made-up velt answers nothing that is published, so the run as a whole is red.)
cat > "$tmp/tools/velt" << 'END'
#!/usr/bin/env bash
case "$1 ${2:-}" in
  "registry serve")
    case $MADE_UP in
      taken) echo "error: cannot listen on 127.0.0.1: Address already in use" >&2; exit 1 ;;
      silent) exec sleep 60 ;;
      elsewhere) echo "velt registry: serving x at http://127.0.0.1:1 (open)"; exec sleep 60 ;;
    esac
    mkdir -p "$MADE/answers"; perl "$MADE_BY/publish/local-files.pl" "$MADE/answers" --registry & own=$!
    trap 'kill $own; exit' TERM
    until [ -e "$MADE/answers/port" ]; do kill -0 $own || exit 1; sleep 0.1; done
    echo "velt registry: serving x at http://127.0.0.1:$(cat "$MADE/answers/port") (open)"; wait $own ;;
  "native build") # (A file for each, as --archive makes them, by the name in package.velt.)
    name=$(sed -n 's/^  name: "\(.*\)",$/\1/p' package.velt); mkdir -p "$6"; echo library > "$6/${name//\//.}-$4.bundle" ;;
  "publish "*) echo "$VELT_REGISTRY $VELT_HOME ${VELT_DENY_DEFAULT_REGISTRY:-} ${VELT_REGISTRY_TOKEN:-none} ${no_proxy:-} ${NO_PROXY:-}" >> "$MADE/published" ;;
esac
END
run() {
  rm -rf "${tmp:?}/made" "${tmp:?}/run"; mkdir "${tmp:?}/made"
  env -u VELT_REGISTRY -u NO_PROXY no_proxy=a.example http_proxy=http://127.0.0.1:9 HTTPS_PROXY=http://127.0.0.1:9 HOME="$tmp/user" PATH="$tmp/tools:$PATH" VELT_HOME="$tmp/user/velt" VELT_REGISTRY_TOKEN=secret MADE="$tmp/made" MADE_BY="$here" MADE_UP="$1" READY=2 ONLY=velvet/math \
    ${asked:+VELT_REGISTRY=$asked} "$here/publish-rehearsal.sh" "$tmp/run" > "$tmp/said" 2>&1
}
for how in taken silent elsewhere; do
  asked=http://127.0.0.1:8099 run $how && bad "a registry that is $how is taken"
  [ ! -e "$tmp/made/published" ] && grep -qE "didn't start|said no address|and not at" "$tmp/said" || bad "$how: published all the same, or stopped for another reason: $(tail -n 3 "$tmp/said")"
done
run well
at=http://127.0.0.1:$(cat "$tmp/made/answers/port")
[ "$(cat "$tmp/made/published")" = "$(printf "$at $tmp/run/publisher 1 none 127.0.0.1,a.example 127.0.0.1\n%.0s" 1 2)" ] || bad "published elsewhere, or with another home: $(cat "$tmp/made/published")"

# What would lead a publish elsewhere is found in what is published, however it is written.
mkdir -p "$tmp/space/packages/one"
space() { printf '%b' "$1" > "$tmp/space/packages/one/package.velt"; perl "$here/publish/no-other-registry.pl" "$tmp/space" > "$tmp/said" 2>&1; }
space 'export const pkg = {\n  // (No registry here.)\n  name: "one",\n};\n' || bad "a manifest without a registry is refused: $(cat "$tmp/said")"
for form in '  registry: "https://a.example",' '{ name: "one", registry: "https://a.example" }' '  registry : "https://a.example",' '  "registry"\n  : "https://a.example",' '  "\\u0072egistry": "x",'; do
  space "export const pkg = {\n$form\n};\n" && bad "silent on: $form"
done
space 'export const pkg = {};\n'; echo x > "$tmp/space/package.local.velt"
perl "$here/publish/no-other-registry.pl" "$tmp/space" > /dev/null && bad "silent on a local file"

# 2. Archives. The made-up repository has one commit, by somebody; the registry one package that is as it should be, and then is not.
git init -q "$tmp/repository"
git -C "$tmp/repository" -c user.name='Wilhelmina Example' -c user.email=12+wilhelmina@example.com -c commit.gpgsign=false commit -q --allow-empty -m one || bad "no commit could be made"
mkdir "$tmp/registry"
perl "$here/publish/local-files.pl" "$tmp/registry" --registry & serving=$!
for _ in $(seq 100); do [ ! -e "$tmp/registry/port" ] || break; sleep 0.1; done
[ -e "$tmp/registry/port" ] || bad "the made-up registry doesn't start"
at=http://127.0.0.1:$(cat "$tmp/registry/port")
# The package as it should be: the files of its archive in $tmp/files, those of its library in $tmp/library. archive <folder> <file>: packs them.
archive() {
  perl -e 'my ($dir, $to) = @ARGV; my @f = sort split /\n/, `cd "$dir" && find . -type f`; open my $o, ">:raw", $to or die; print $o "VELTPKG1\n";
    for (@f) { s{^\./}{}; open my $i, "<:raw", "$dir/$_" or die; local $/; my $t = <$i> // ""; print $o "$_\n", length $t, "\n", $t }' "$1" "$2"
}
fresh() {
  rm -rf "${tmp:?}/files" "${tmp:?}/registry/velvet" "${tmp:?}/prepared"; mkdir -p "${tmp:?}/library/shared" "${tmp:?}/files/src" "${tmp:?}/files/native" "${tmp:?}/registry/velvet/use/0.7.0" "${tmp:?}/made"
  echo 'export const one = 1;' > "$tmp/files/src/lib.velt"
  printf '%s\n' 'export const pkg: Package = {' '  native: {' '    targets: ["x86_64-unknown-linux-gnu"],' '  },' '};' > "$tmp/files/package.velt"
  echo a > "$tmp/files/LICENSE-MIT"; echo b > "$tmp/files/LICENSE-APACHE"; echo c > "$tmp/files/native/one.c"
  echo '# velvet/use' > "$tmp/registry/velvet/use/0.7.0/readme.answer"
  echo '{"versions":[{"version":"0.7.0","description":"One.","dependencies":{}}]}' > "$tmp/registry/velvet/use/index.answer"
  # As it was prepared, and the library that was made for it.
  mkdir -p "$tmp/prepared/packages/use"
  { echo '  name: "velvet/use",'; cat "$tmp/files/package.velt"; } > "$tmp/prepared/packages/use/package.velt"
  echo 'built' > "$tmp/library/shared/libone.so"
  echo '{"package":"velvet/use","version":"0.7.0","target":"x86_64-unknown-linux-gnu"}' > "$tmp/library/native.json"
}
# looks: what archives.pl says of it, and whether it is content.
made=$tmp/made/velvet.use-x86_64-unknown-linux-gnu.bundle
looks() {
  rm -f "${made:?}"; [ -n "${no_library:-}" ] || archive "${library:-$tmp/library}" "$made"
  [ -n "${no_record:-}" ] || echo "{\"format\":1,\"libraries\":{\"x86_64-unknown-linux-gnu\":{\"archive\":\"sha256:$(perl -MDigest::SHA -e 'print Digest::SHA->new(256)->addfile(shift, "b")->hexdigest' "${recorded:-$made}" 2> /dev/null)\"}}}" > "$tmp/files/native-libraries.json"
  archive "$tmp/files" "$tmp/registry/velvet/use/0.7.0.answer"
  rm -rf "${tmp:?}/out"
  perl "$here/publish/archives.pl" ${day:-} --repository "$tmp/repository" --prepared "$tmp/prepared" --libraries "$tmp/made" --sizes "$tmp/sizes" "$at" 0.7.0 "$tmp/out" velvet/use > "$tmp/said" 2>&1
}
told() { ! looks && grep -q "$1" "$tmp/said" || bad "nothing is said of: $1 ($(head -c 300 "$tmp/said"))"; }
fresh; looks || bad "told of a package that is as it should be: $(cat "$tmp/said")"
grep -q 'velvet/use ' "$tmp/sizes" || bad "no size is written down"
fresh; mkdir "$tmp/files/src/tests"; echo x > "$tmp/files/src/tests/a.velt"; told 'src/tests/a.velt is for tests'
fresh; echo x > "$tmp/files/src/a.test.velt"; told 'src/a.test.velt is for tests'
fresh; echo x > "$tmp/files/mutations.txt"; told 'mutations.txt: what is that for'
fresh; echo x > "$tmp/files/native/one.o"; told 'native/one.o is what a build left'
fresh; echo '// by Wilhelmina' >> "$tmp/files/src/lib.velt"; told 'src/lib.velt names a person'
fresh; echo '/* /Users/wilma/code */' >> "$tmp/files/native/one.c"; told 'names a folder of a machine: /Users/wilma'
fresh; echo '// C:\Users\wilma\code' >> "$tmp/files/src/lib.velt"; told 'names a folder of a machine: C:.Users.wilma'
fresh; rm "${tmp:?}/files/LICENSE-MIT"; told "hasn't both licences"
fresh; rm "${tmp:?}/files/src/lib.velt"; told 'has nothing in src'
fresh; rm "${tmp:?}/registry/velvet/use/0.7.0/readme.answer"; told 'has no README.md'
fresh; no_library=1 told 'no library was made for x86_64-unknown-linux-gnu'
fresh; library="$tmp/files" told "there is no library in what was made"
fresh; recorded="$tmp/files/LICENSE-MIT" told 'names another library for'
fresh; no_record=1 told 'has libraries for others than it promises'
fresh; : > "$tmp/library/shared/libone.so"; told "there is no library in what was made"
fresh; perl -e 'print "x" x (16 * 1024 * 1024)' > "$tmp/files/src/large.velt"; told 'is over 16 MiB'
fresh; perl -e 'print "x" x (512 * 1024 + 1)' > "$tmp/registry/velvet/use/0.7.0/readme.answer"; told 'README.md over 512 KiB'
fresh; sed -i.bak 's/linux-gnu/linux-musl/' "${tmp:?}/library/native.json"; rm "${tmp:?}/library/native.json.bak"; told "says that it is another one's"
fresh; sed -i.bak '/targets/d' "${tmp:?}/files/package.velt"; rm "${tmp:?}/files/package.velt.bak"; told 'promises other systems'
fresh; echo others > "$tmp/prepared/packages/use/NOTICE"; told "NOTICE isn't in it"
fresh; sed -i.bak 's#"dependencies":{}#"dependencies":{"velvet/two":"0.7.0"}#' "$tmp/registry/velvet/use/index.answer"; told "needs velvet/two, which isn't published"
fresh; sed -i.bak 's#"One\."#""#' "$tmp/registry/velvet/use/index.answer"; told 'has no description'
fresh; sed -i.bak 's#0\.7\.0#0.6.0#' "$tmp/registry/velvet/use/index.answer"; told "isn't in the registry as 0.7.0"

# A half for a page beside src is told of where it isn't in the archive; a line of open.txt lets that wait, and nothing else. On the day any line is a fault, also
# one of a package that isn't asked for, and a line has to go when it isn't so any more.
mkdir -p "$tmp/repository/scripts/publish"; list=$tmp/repository/scripts/publish/open.txt
half() { fresh; mkdir "$tmp/prepared/packages/use/browser"; echo x > "$tmp/prepared/packages/use/browser/half.ts"; echo x > "$tmp/prepared/packages/use/browser/lib.d.ts"; }
half; told "its half for a page isn't in it"
echo "velvet/use: its half for a page isn't in it | it is moved" > "$list"
half; looks && grep -q '^OPEN velvet/use: its half' "$tmp/said" || bad "what is open isn't said, or is a fault: $(cat "$tmp/said")"
half; day=--day told 'on the day nothing is open'
half; echo x > "$tmp/files/src/half.ts"; told 'is no longer so'
fresh; told 'is no longer so'
echo "velvet/web: its half for a page isn't in it | it is moved" > "$list"; fresh; day=--day told 'on the day nothing is open'
for line in "velvet/use: hasn't both licences of Velvet: | never" "velvet/kit: its half for a page isn't in it | never" "velvet/use: its half for a page isn't in it"; do echo "$line" > "$list"; fresh; told "this can't wait"; done
rm "${list:?}"

# The record of what is there: the same is right, another sum or something more is told of, and what isn't there yet only where all is to be there.
record() { perl "$here/publish/record.pl" "$@" > "$tmp/said" 2>&1; }
fresh; sed -i.bak 's/"description"/"checksum":"sha256:0","native":{"x86_64-unknown-linux-gnu":"sha256:1"},"description"/' "$tmp/registry/velvet/use/index.answer"; looks
record "$at" 0.7.0 velvet/use || bad "no record: $(cat "$tmp/said")"
[ "$(wc -l < "$tmp/said" | tr -d ' ')" = 2 ] || bad "a record without the library: $(cat "$tmp/said")"; cp "$tmp/said" "$tmp/record"
record --against "$tmp/record" "$at" 0.7.0 || bad "another one than itself: $(cat "$tmp/said")"
grep -qx '1 of 1 packages, 1 of 1 libraries are there' "$tmp/said" || bad "packages and libraries aren't counted apart: $(cat "$tmp/said")"
echo "velvet/two files sha256:2" >> "$tmp/record"
record --against "$tmp/record" --partial "$at" 0.7.0 || bad "what isn't there yet is a fault: $(cat "$tmp/said")"
record --against "$tmp/record" "$at" 0.7.0 && bad "silent on what isn't there"
sed 's/sha256:0/sha256:9/' "$tmp/record" > "$tmp/other"; record --against "$tmp/other" --partial "$at" 0.7.0 && bad "silent on another package"
sed 's/sha256:1/sha256:9/' "$tmp/record" > "$tmp/other"; record --against "$tmp/other" --partial "$at" 0.7.0 && bad "silent on another library"
cp "$tmp/registry/velvet/use/index.answer" "$tmp/index"
sed 's/"checksum":"sha256:0",//' "$tmp/index" > "$tmp/registry/velvet/use/index.answer"; record --against "$tmp/record" --partial "$at" 0.7.0 && bad "a version that is there without its sum is waited for"
sed 's/"native":{[^}]*},//' "$tmp/index" > "$tmp/registry/velvet/use/index.answer"; record --against "$tmp/record" --partial "$at" 0.7.0 && bad "a version that is there without its library is waited for"
sed 's/"0\.7\.0"/"0.6.0"/' "$tmp/index" > "$tmp/registry/velvet/use/index.answer"; record --against "$tmp/record" --partial "$at" 0.7.0 || bad "another version of a package is a fault: $(cat "$tmp/said")"
cp "$tmp/index" "$tmp/registry/velvet/use/index.answer"
grep -v linux "$tmp/record" > "$tmp/other"; record --against "$tmp/other" --partial "$at" 0.7.0 && bad "silent on a library that nobody made"

# The addresses of our release: each package with C has its own, and what is fetched from there is what was made.
perl "$here/publish/released.pl" "$here/.." > "$tmp/said" 2>&1 || bad "the packages' addresses: $(cat "$tmp/said")"
release="$tmp/release"; mkdir -p "$release/v0.7.0" "$tmp/gathered" "$tmp/own/packages/use"
perl "$here/publish/local-files.pl" "$release" & releasing=$!
for _ in $(seq 100); do [ ! -e "$release/port" ] || break; sleep 0.1; done
base=http://127.0.0.1:$(cat "$release/port")
own() { printf '%s\n' '  name: "velvet/use",' '  native: {' '    targets: ["x86_64-unknown-linux-gnu"],' "$1" '  },' > "$tmp/own/packages/use/package.velt"; }
released() { perl "$here/publish/released.pl" --base "$base" "$tmp/own" 0.7.0 "$tmp/gathered" > "$tmp/said" 2>&1; }
file=velvet.use-x86_64-unknown-linux-gnu.bundle; echo one > "$tmp/gathered/$file"; echo one > "$release/v0.7.0/$file"
own "    prebuilt: { url: \"$base/v{version}/velvet.use-{triple}.bundle\" },"; released || bad "told of a release that is right: $(cat "$tmp/said")"
echo two > "$release/v0.7.0/$file"; released && bad "silent on another library in the release"
rm "$release/v0.7.0/$file"; released && bad "silent on one that isn't in the release"
echo one > "$release/v0.7.0/$file"; rm "${tmp:?}/gathered/$file"; released && bad "silent on one that nobody made"
echo one > "$tmp/gathered/$file"
# What is looked at before the day's command, and again before going on: all as it was rehearsed, or it says what isn't.
mkdir -p "$tmp/own/scripts"; cp -R "$here/publish" "$tmp/own/scripts/"; printf '%s\n' 'export const workspace = {' '  version: "0.7.0",' '};' > "$tmp/own/velt.workspace.velt"
as_own() { git -C "$tmp/own" -c user.name=x -c user.email=x@example.com -c commit.gpgsign=false "$@"; }
git init -q "$tmp/own"; as_own add -A; as_own commit -qm one
before() {
  ( for name in $(env | sed -n 's/^\(VELT_[A-Z_]*\)=.*/\1/p'); do unset "$name"; done
    [ -z "${set_here:-}" ] || export VELT_REGISTRY_TOKEN=very-secret
    "$tmp/own/scripts/publish/before.sh" --base "$base" "$tmp/gathered" "$at" 0.7.0 ) > "$tmp/said" 2>&1
}
no() { before && bad "before.sh is silent: $1"; grep -q "$1" "$tmp/said" || bad "before.sh doesn't say: $1 ($(head -c 400 "$tmp/said"))"; }
no 'left no commit.txt'
cp "$tmp/record" "$tmp/gathered/record.txt"; as_own rev-parse HEAD > "$tmp/gathered/commit.txt"
before || bad "before.sh refuses what is right: $(cat "$tmp/said")"
set_here=1 no 'set here: VELT_REGISTRY_TOKEN'; grep -q very-secret "$tmp/said" && bad "before.sh shows a token"
echo x > "$tmp/package.local.velt"; no 'package.local.velt is in force'; rm "${tmp:?}/package.local.velt"
echo '*package.local.velt' >> "$tmp/own/.git/info/exclude"
for at_it in "" packages/use/; do echo x > "$tmp/own/${at_it}package.local.velt"; no 'package.local.velt'; rm "${tmp:?}/own/${at_it}package.local.velt"; done
mkdir "$tmp/own/apps"; echo x > "$tmp/own/apps/package.local.velt"; before || bad "the apps' own local file is refused: $(cat "$tmp/said")"
echo x > "$tmp/own/new"; no "isn't the commit as it is"; rm "${tmp:?}/own/new"
echo x > "$tmp/own/packages/use/c-headers.json"; before || bad "what velt publish makes itself is refused: $(cat "$tmp/said")"
as_own commit -q --allow-empty -m two; no 'and the last rehearsal had'; as_own rev-parse HEAD > "$tmp/gathered/commit.txt"
# (A git that fails says nothing, as it does of a checkout that is clean.)
mkdir "$tmp/failing"; printf '#!/bin/sh\ncase "$*" in *status*) exit 128 ;; esac\nexec "%s" "$@"\n' "$(command -v git)" > "$tmp/failing/git"; chmod +x "$tmp/failing/git"
PATH="$tmp/failing:$PATH" no "git can't say"
env -u VELT_REGISTRY RELEASE="$tmp/gathered" PATH="$tmp/failing:$tmp/tools:$PATH" "$here/publish-rehearsal.sh" "$tmp/unsaid" > "$tmp/said" 2>&1 && bad "a rehearsal with RELEASE goes on without knowing how the checkout is"
grep -q "git can't say" "$tmp/said" || bad "it stops for another reason: $(tail -n 3 "$tmp/said")"
echo two > "$release/v0.7.0/$file"; no "our release isn't what was made"; echo one > "$release/v0.7.0/$file"
sed 's/sha256:0/sha256:9/' "$tmp/record" > "$tmp/gathered/record.txt"; no "isn't what was rehearsed"; cp "$tmp/record" "$tmp/gathered/record.txt"
before || bad "before.sh refuses what is right again: $(cat "$tmp/said")"
own "    prebuilt: { url: \"$base/v{version}/velvet.web-{triple}.bundle\" },"; released && bad "silent on another package's address"
own ''; released && bad "silent on a package without an address"

# 3. A README.md: what it says becomes an app and its commands; what it leaves out is told of.
mkdir "$tmp/package"; echo '  name: "velvet/use",' > "$tmp/package/package.velt"
whole() {
  printf '%s\n' '# velvet/use' '' '**Runs on:** Linux.' '' '```sh' 'velt add velvet/two' 'velt add velvet/use' '```' '' 'It wants `allowNative: ["velvet/use"]`.' '' \
    '```ts' 'function main() { console.log(1); }' '```' '' '```text' '1' '```' > "$tmp/package/README.md"
}
example() { rm -rf "${tmp:?}/app"; perl "$here/publish/first-example.pl" "${tmp:?}/package" "${tmp:?}/app" > "${tmp:?}/said" 2>&1; }
whole; example || bad "a whole README.md is refused: $(cat "$tmp/said")"
[ "$(cat "$tmp/said")" = "$(printf '%s\n' 'add velvet/two' 'add velvet/use' 'run src/main.velt')" ] || bad "other commands than README.md's: $(cat "$tmp/said")"
grep -q 'allowNative: \["velvet/use"\]' "$tmp/app/package.velt" && grep -q 'console.log(1)' "$tmp/app/src/main.velt" && [ "$(cat "$tmp/app/prints.txt")" = 1 ] || bad "another app than README.md's"
for part in '# velvet/use' 'Runs on' 'velt add velvet/use' '```ts'; do
  whole; grep -vF -- "$part" "$tmp/package/README.md" > "$tmp/less"; mv "$tmp/less" "$tmp/package/README.md"
  ! example || bad "a README.md without \"$part\" is taken"
done
whole; sed -i.bak 's/^velt add velvet.two$/velt publish/' "$tmp/package/README.md"; example && bad "a README.md's \"velt publish\" would be run"

# The repository's own README.md: its first app, and what makes that another one.
first() { rm -rf "${tmp:?}/app"; perl "$here/outside/first-app.pl" "${1:-$tmp/README.md}" "${tmp:?}/app" > "${tmp:?}/said" 2>&1; }
first "$here/../README.md" || bad "README.md's first app is refused: $(cat "$tmp/said")"
[ "$(cat "$tmp/said")" = "$(printf 'install\nrun')" ] && grep -q '<Counter />' "$tmp/app/src/main.velt" && grep -q 'velvet/native' "$tmp/app/package.velt" || bad "another first app than README.md's"
for change in 's/^velt run$/velt publish/' 's/^velt install$//' 's/const Counter/const Other/' 's/name: "counter"/name: "other"/' 's/^## Your first app/## An app/'; do
  sed "$change" "$here/../README.md" > "$tmp/README.md"; first && bad "README.md is taken after $change"
  grep -q '^first-app: README.md' "$tmp/said" || bad "$change is refused for another reason: $(head -c 300 "$tmp/said")"
done

# What is true only before the day, in a README.md that is published, in one that isn't, and in a guide.
mkdir -p "$tmp/texts/packages/use" "$tmp/texts/packages/own" "$tmp/texts/docs"
echo '  name: "velvet/use",' > "$tmp/texts/packages/use/package.velt"; echo '  private: true,' > "$tmp/texts/packages/own/package.velt"
until_() { perl "$here/publish/until.pl" "$@" "$tmp/texts" > "$tmp/said"; }
echo 'Runs here.' > "$tmp/texts/packages/use/README.md"; echo 'Made from a checkout of Velvet'"'"'s repository.' > "$tmp/texts/packages/own/README.md"
until_ --packages || bad "told of a private package: $(cat "$tmp/said")"
printf 'One.\nIt is made from a checkout\nof Velvet'"'"'s repository.\n' > "$tmp/texts/packages/use/README.md"
until_ --packages && bad "silent on a sentence that goes on in the next line"
grep -q '^packages/use/README.md:2: ' "$tmp/said" || bad "another place than the one: $(cat "$tmp/said")"
echo 'Runs here.' > "$tmp/texts/packages/use/README.md"; echo 'The command comes with a coming Velt.' > "$tmp/texts/docs/start.md"
until_ --packages || bad "told of a guide before the day"
echo 'Runs here.' > "$tmp/texts/README.md"; mkdir "$tmp/texts/docs/framework"; echo 'Runs here.' > "$tmp/texts/docs/framework/README.md"
until_ && bad "silent on a guide"
[ "$(cat "$tmp/said")" = 'docs/start.md:1: "a coming Velt"' ] || bad "another place than the guide's: $(cat "$tmp/said")"
echo 'Runs here.' > "$tmp/texts/docs/start.md"; printf '# Velvet\n\n| Pages | yes, its script made in a checkout of this repository so far |\n' > "$tmp/texts/README.md"
until_ --packages || bad "told of the repository's README.md before the day"
until_ && bad "silent on the repository's README.md"
[ "$(cat "$tmp/said")" = 'README.md:3: "checkout of this repository"' ] || bad "another place than README.md's: $(cat "$tmp/said")"
echo 'Runs here.' > "$tmp/texts/README.md"; until_ || bad "told of texts that are right: $(cat "$tmp/said")"
# What can't be looked at is no clean answer, and no sentence either.
rm "${tmp:?}/texts/packages/use/README.md"; until_ --packages 2> /dev/null; [ $? = 2 ] || bad "a README.md that isn't there is no fault"
perl "$here/publish/until.pl" "$tmp/nowhere" > /dev/null 2>&1; [ $? = 2 ] || bad "a folder that isn't there is no fault"

# 4. A lock where one stayed.
lock() { echo "{\"packages\":{\"velvet/use\":{\"version\":\"$1\"},\"velvet/two\":{\"version\":\"0.7.1\"}}}" > "$tmp/lock.json"; }
lock 0.7.1; perl "$here/publish/locked.pl" "$tmp/lock.json" 0.7.1 > /dev/null || bad "told of a lock that is right"
lock 0.7.0; perl "$here/publish/locked.pl" "$tmp/lock.json" 0.7.1 > "$tmp/said" && bad "silent on a package that stayed"
grep -q 'velvet/use is at 0.7.0' "$tmp/said" || bad "it doesn't say which one stayed"
echo '{}' > "$tmp/lock.json"; perl "$here/publish/locked.pl" "$tmp/lock.json" 0.7.1 > /dev/null && bad "a lock without Velvet is taken for right"
exit 0
