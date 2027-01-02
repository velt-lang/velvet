#!/usr/bin/env bash
# scripts/publish-rehearsal-test.sh: what publish-rehearsal.sh looks at is noticed when it is wrong: another registry than this machine's, an archive with what
# doesn't belong in it or without what does, a README.md that leaves something out, and a package that stayed at the old version. With a made-up
# registry and a made-up velt: nothing is built.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d); serving=''
trap '[ -z "$serving" ] || kill "$serving" 2> /dev/null; rm -rf "$tmp"' EXIT
bad() { echo "publish-rehearsal-test: $*" >&2; exit 1; }

# 1. Another address: nothing of velt's is called.
mkdir "$tmp/tools"
printf '#!/bin/sh\necho "$@" >> "%s/called"\n' "$tmp" > "$tmp/tools/velt"; chmod +x "$tmp/tools/velt"
for address in https://registry.veltpm.com http://registry.example.com:8091 http://localhost:8091 http://127.0.0.1.example.com:80 http://127.0.0.1:80@example.com /some/folder; do
  PATH="$tmp/tools:$PATH" VELT_REGISTRY=$address "$here/publish-rehearsal.sh" "$tmp/other" > "$tmp/said" 2>&1 && bad "it takes $address"
  grep -q "isn't this machine" "$tmp/said" || bad "$address is refused for another reason: $(head -c 300 "$tmp/said")"
  [ ! -e "$tmp/called" ] && [ ! -e "$tmp/other" ] || bad "something was done before $address was refused"
done

# 2. Archives. The made-up repository has one commit, by somebody; the registry one package that is as it should be, and then is not.
git init -q "$tmp/repository"
git -C "$tmp/repository" -c user.name='Wilhelmina Example' -c user.email=12+wilhelmina@example.com -c commit.gpgsign=false commit -q --allow-empty -m one || bad "no commit could be made"
mkdir "$tmp/registry"
perl "$here/publish/made-up-registry.pl" "$tmp/registry" & serving=$!
for _ in $(seq 100); do [ ! -e "$tmp/registry/port" ] || break; sleep 0.1; done
[ -e "$tmp/registry/port" ] || bad "the made-up registry doesn't start"
at=http://127.0.0.1:$(cat "$tmp/registry/port")
# The package as it should be: files of its archive as <path> <text>, in $tmp/files. archive <name>: packs them there.
archive() {
  perl -e 'my ($dir, $to) = @ARGV; my @f = sort split /\n/, `cd "$dir" && find . -type f`; open my $o, ">:raw", $to or die; print $o "VELTPKG1\n";
    for (@f) { s{^\./}{}; open my $i, "<:raw", "$dir/$_" or die; local $/; my $t = <$i> // ""; print $o "$_\n", length $t, "\n", $t }' "$tmp/files" "$1"
}
fresh() {
  rm -rf "$tmp/files" "$tmp/registry/velvet"; mkdir -p "$tmp/files/src" "$tmp/files/native" "$tmp/registry/velvet/one/0.7.0/native"
  echo 'export const one = 1;' > "$tmp/files/src/lib.velt"
  printf '%s\n' 'export const pkg: Package = {' '  native: {' '    targets: ["x86_64-unknown-linux-gnu"],' '  },' '};' > "$tmp/files/package.velt"
  echo a > "$tmp/files/LICENSE-MIT"; echo b > "$tmp/files/LICENSE-APACHE"; echo c > "$tmp/files/native/one.c"
  echo '# velvet/one' > "$tmp/registry/velvet/one/0.7.0/readme.answer"
  echo '{"versions":[{"version":"0.7.0","description":"One.","dependencies":{}}]}' > "$tmp/registry/velvet/one/index.answer"
}
# looks: what archives.pl says of it, and whether it is content.
looks() {
  archive "$tmp/registry/velvet/one/0.7.0.answer"
  [ -n "${no_library:-}" ] || cp "$tmp/registry/velvet/one/0.7.0.answer" "$tmp/registry/velvet/one/0.7.0/native/x86_64-unknown-linux-gnu.answer"
  rm -rf "$tmp/out"
  perl "$here/publish/archives.pl" ${day:-} --repository "$tmp/repository" --sizes "$tmp/sizes" "$at" 0.7.0 "$tmp/out" velvet/one > "$tmp/said" 2>&1
}
told() { ! looks && grep -q "$1" "$tmp/said" || bad "nothing is said of: $1 ($(head -c 300 "$tmp/said"))"; }
fresh; looks || bad "told of a package that is as it should be: $(cat "$tmp/said")"
grep -q 'velvet/one ' "$tmp/sizes" || bad "no size is written down"
fresh; mkdir "$tmp/files/src/tests"; echo x > "$tmp/files/src/tests/a.velt"; told 'src/tests/a.velt is for tests'
fresh; echo x > "$tmp/files/src/a.test.velt"; told 'src/a.test.velt is for tests'
fresh; echo x > "$tmp/files/mutations.txt"; told 'mutations.txt: what is that for'
fresh; echo x > "$tmp/files/native/one.o"; told 'native/one.o is what a build left'
fresh; echo '// by Wilhelmina' >> "$tmp/files/src/lib.velt"; told 'src/lib.velt names a person'
fresh; echo '/* /Users/wilma/code */' >> "$tmp/files/native/one.c"; told 'names a folder of a machine: /Users/wilma'
fresh; echo '// C:\Users\wilma\code' >> "$tmp/files/src/lib.velt"; told 'names a folder of a machine: C:.Users.wilma'
fresh; rm "$tmp/files/LICENSE-MIT"; told "hasn't both licences"
fresh; rm "$tmp/files/src/lib.velt"; told 'has nothing in src'
fresh; rm "$tmp/registry/velvet/one/0.7.0/readme.answer"; told 'has no README.md'
fresh; no_library=1 told 'has no library for x86_64-unknown-linux-gnu'
fresh; sed -i.bak 's#"dependencies":{}#"dependencies":{"velvet/two":"0.7.0"}#' "$tmp/registry/velvet/one/index.answer"; told "needs velvet/two, which isn't published"
fresh; sed -i.bak 's#"One\."#""#' "$tmp/registry/velvet/one/index.answer"; told 'has no description'
fresh; sed -i.bak 's#0\.7\.0#0.6.0#' "$tmp/registry/velvet/one/index.answer"; told "isn't in the registry as 0.7.0"

# What the repository has beside src for a page is told of where it isn't in the archive; a line of open.txt makes it no fault, but for the day, and has to go when
# it isn't so any more.
mkdir -p "$tmp/repository/packages/one/browser" "$tmp/repository/scripts/publish"
echo '  name: "velvet/one",' > "$tmp/repository/packages/one/package.velt"; echo x > "$tmp/repository/packages/one/browser/half.ts"; echo x > "$tmp/repository/packages/one/browser/lib.d.ts"
fresh; told "its half for a page isn't in it"
echo "velvet/one: its half for a page isn't in it | it is moved" > "$tmp/repository/scripts/publish/open.txt"
fresh; looks && grep -q '^OPEN velvet/one: its half' "$tmp/said" || bad "what is open isn't said, or is a fault: $(cat "$tmp/said")"
day=--day told "its half for a page isn't in it"
fresh; echo x > "$tmp/files/src/half.ts"; told 'is no longer so'
rm -r "$tmp/repository/packages" "$tmp/repository/scripts"

# 3. A README.md: what it says becomes an app and its commands; what it leaves out is told of.
mkdir "$tmp/package"; echo '  name: "velvet/one",' > "$tmp/package/package.velt"
whole() {
  printf '%s\n' '# velvet/one' '' '**Runs on:** Linux.' '' '```sh' 'velt add velvet/two' 'velt add velvet/one' '```' '' 'It wants `allowNative: ["velvet/one"]`.' '' \
    '```ts' 'function main() { console.log(1); }' '```' '' '```text' '1' '```' > "$tmp/package/README.md"
}
example() { rm -rf "$tmp/app"; perl "$here/publish/first-example.pl" "$tmp/package" "$tmp/app" > "$tmp/said" 2>&1; }
whole; example || bad "a whole README.md is refused: $(cat "$tmp/said")"
[ "$(cat "$tmp/said")" = "$(printf '%s\n' 'add velvet/two' 'add velvet/one' 'run src/main.velt')" ] || bad "other commands than README.md's: $(cat "$tmp/said")"
grep -q 'allowNative: \["velvet/one"\]' "$tmp/app/package.velt" && grep -q 'console.log(1)' "$tmp/app/src/main.velt" && [ "$(cat "$tmp/app/prints.txt")" = 1 ] || bad "another app than README.md's"
for part in '# velvet/one' 'Runs on' 'velt add velvet/one' '```ts'; do
  whole; grep -vF -- "$part" "$tmp/package/README.md" > "$tmp/less"; mv "$tmp/less" "$tmp/package/README.md"
  ! example || bad "a README.md without \"$part\" is taken"
done

# 4. A lock where one stayed.
lock() { echo "{\"packages\":{\"velvet/one\":{\"version\":\"$1\"},\"velvet/two\":{\"version\":\"0.7.1\"}}}" > "$tmp/lock.json"; }
lock 0.7.1; perl "$here/publish/locked.pl" "$tmp/lock.json" 0.7.1 > /dev/null || bad "told of a lock that is right"
lock 0.7.0; perl "$here/publish/locked.pl" "$tmp/lock.json" 0.7.1 > "$tmp/said" && bad "silent on a package that stayed"
grep -q 'velvet/one is at 0.7.0' "$tmp/said" || bad "it doesn't say which one stayed"
echo '{}' > "$tmp/lock.json"; perl "$here/publish/locked.pl" "$tmp/lock.json" 0.7.1 > /dev/null && bad "a lock without Velvet is taken for right"
exit 0
