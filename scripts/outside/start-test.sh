#!/usr/bin/env bash
# scripts/outside/start-test.sh: start.sh with a velt that only writes down what it is asked: it publishes nothing when a package or a file above names
# another place for packages, publishes to the trial's own registry alone, and leaves no server behind, whether that says nothing or the trial is stopped.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 2
root=$PWD bad=0
work=$(mktemp -d) && [ -n "$work" ] || { echo "start-test: no new folder" >&2; exit 2; }
trap 'rm -rf "$work"' EXIT
source scripts/env.sh
unready() { echo "start-test: $1" >&2; exit 2; }
mkdir -p "$work/bin" "$work/velt/packages/http-server/src" || unready "no folders"
echo 'export const pkg: Package = { name: "velt/net/http/server", version: "0.1.0" };' > "$work/velt/packages/http-server/package.velt" || unready "no package"
echo > "$work/velt/LICENSE-MIT"
# A server writes down its number and lives. With $FIRST=1 the first one says that it listens; else none does. A window that is to be told that there is a
# server writes down when it is.
cat > "$work/bin/server" <<'END' || unready "no server"
#!/usr/bin/env bash
echo $$ >> "$RECORD.servers"
if [ -n "${FIRST:-}" ] && [ "$(grep -c . "$RECORD.servers")" = 1 ]; then echo "books: here"; fi
exec sleep 600
END
cat > "$work/bin/walk" <<'END' || unready "no window"
#!/usr/bin/env bash
[ "${1:-}" = later ] || exit 0
echo "window: nobody is there"
if read -r _; then echo "told" >> "$RECORD.told"; fi
END
cat > "$work/bin/velt" <<'END' || unready "no velt"
#!/usr/bin/env bash
echo "$1 $VELT_REGISTRY ${VELT_DENY_DEFAULT_REGISTRY:-} ${VELT_REGISTRY_TOKEN:-none}" >> "$RECORD"
while [ $# -gt 1 ]; do
  if [ "$1" = -o ]; then case $2 in *.server|*.walk) cp "$(dirname "$0")/${2##*.}" "$2" ;; esac; fi
  shift
done
END
chmod +x "$work/bin/server" "$work/bin/walk" "$work/bin/velt" || unready "they can't be run"
# (Words of this test's own, which whoever starts it may have said for something else.)
unset FIRST READY
export RECORD=$work/record VELT_REGISTRY_TOKEN=secret VELT_PACKAGES=$work/velt/packages PATH="$work/bin:$PATH"
# (Never the real one: it would publish.)
hash -r; [ "$(command -v velt)" = "$work/bin/velt" ] || unready "another velt is found before the one that only writes down"
velt probe; grep -q "^probe" "$RECORD" || unready "the velt that only writes down doesn't"
trial() { exec scripts/outside/start.sh "$root" "$1" window; }
is() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: $2, not $3"; tail -n 20 "$work/said"; bad=1; fi; }
asked() { grep -c "^publish" "$RECORD" 2> /dev/null || true; }
alive() { local it n=0; for it in $(cat "$RECORD.servers" 2> /dev/null); do ! kill -0 "$it" 2> /dev/null || n=$((n + 1)); done; echo $n; }

cp "$work/velt/packages/http-server/package.velt" "$work/kept"
echo 'export const other = { registry: "https://registry.example" };' >> "$work/velt/packages/http-server/package.velt"
: > "$RECORD"; mkdir "$work/one"; (trial "$work/one") > "$work/said" 2>&1; is "a package that names a registry ends it" $? 2
is "and nothing was published" "$(asked)" 0
cp "$work/kept" "$work/velt/packages/http-server/package.velt"

sed 's/version: "0.1.0"/version: "0.1.0", dependencies: { "velvet\/core": { path: "..\/core" } }/' "$work/kept" > "$work/velt/packages/http-server/package.velt"
: > "$RECORD"; mkdir "$work/path"; (trial "$work/path") > "$work/said" 2>&1; is "so does one that takes a package from a folder" $? 2
is "and nothing was published" "$(asked)" 0
cp "$work/kept" "$work/velt/packages/http-server/package.velt"

mkdir -p "$work/above/two"; echo > "$work/above/package.local.velt"
: > "$RECORD"; (trial "$work/above/two") > "$work/said" 2>&1; is "a file above that leads elsewhere ends it" $? 2
is "and nothing was published" "$(asked)" 0

: > "$RECORD"; mkdir "$work/three"; READY=2; export READY; (trial "$work/three") > "$work/said" 2>&1; is "a server that never listens ends it" $? 1
is "after all was published" "$(asked)" "$(find "$work/three/publish" -mindepth 1 -maxdepth 1 | wc -l | tr -d ' ')"
is "to its own registry alone" "$(sort -u "$RECORD" | grep -vc " $work/three/registry 1 none$")" 0
is "the server was there" "$(grep -c . "$RECORD.servers")" 1
is "and is gone" "$(alive)" 0

: > "$RECORD"; : > "$RECORD.servers"; mkdir "$work/four"
READY=600 trial "$work/four" > "$work/said" 2>&1 & running=$!
until=$((SECONDS + 120)); until [ -s "$RECORD.servers" ] || [ $SECONDS -ge $until ]; do sleep 0.1; done
is "a server waits" "$(alive)" 1
kill "$running"; wait "$running"
until=$((SECONDS + 20)); until [ "$(alive)" = 0 ] || [ $SECONDS -ge $until ]; do sleep 0.1; done
is "and is gone when the trial is stopped" "$(alive)" 0

# One that listened says nothing for the next.
: > "$RECORD"; : > "$RECORD.servers"; mkdir "$work/five"
export FIRST=1 READY=2; (trial "$work/five") > "$work/said" 2>&1; is "a second server that never listens ends it" $? 1
is "two were started" "$(grep -c . "$RECORD.servers")" 2
is "the window isn't told of it" "$(cat "$RECORD.told" 2> /dev/null)" ""
is "and both are gone" "$(alive)" 0
exit $bad
