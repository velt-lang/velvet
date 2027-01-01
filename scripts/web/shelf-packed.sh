#!/usr/bin/env bash
# scripts/web/shelf-packed.sh: the shelf as its package has it. Packs apps/shelf by `velt pack web` on Linux, with a key, a database, a folder of data and
# a file of its own left beside it on purpose; looks that none of the first three is in the archive; unpacks that elsewhere, starts the program from another folder
# with nothing of this shell's environment, and walks through it in a browser without scripts (shelf-walk.mjs). $BROWSER: the Chromium to use.
# (It takes a coming Velt: the packer asks for its own linker, so that the program starts on older systems too. The packer is started by its file, as
# the pinned Velt has no `velt pack`.)
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
source "$root/scripts/env.sh"
app=$root/apps/shelf secret=7c1f-nobody-may-read-this-9e02
# (What is left beside the app, and taken away again. One that is there already is somebody's: then nothing is done.)
left=(.env site.key shelf.db data assets)
for one in "${left[@]}"; do [ ! -e "$app/$one" ] || { echo "shelf-packed: $app/$one is there already" >&2; exit 2; }; done
top=$(mktemp -d); server=
ends() {
  [ -z "$server" ] || kill "$server" 2> /dev/null || true
  rm -f "$app/.env" "$app/site.key" "$app/shelf.db" "$app/data/books.json" "$app/assets/.env" "$app/assets/letter.txt"
  for folder in data assets; do [ ! -d "$app/$folder" ] || rmdir "$app/$folder"; done
  rm -rf "$top"
}
trap ends EXIT
bad=0
is() { local name=$1; shift; if "$@" > /dev/null 2>&1; then echo "ok   $name"; else echo "FAIL $name"; bad=1; fi; }
none() { ! "$@"; }

mkdir "$app/data" "$app/assets"
echo "KEYS=$secret" | tee "$app/.env" > "$app/assets/.env"; echo "$secret" > "$app/site.key"; echo "$secret" > "$app/data/books.json"
printf 'SQLite format 3\0%s' "$secret" > "$app/shelf.db"; echo "a letter of the server's own" > "$app/assets/letter.txt"
(cd "$app" && "$root/scripts/limit.pl" "${LIMIT:-1200}" velt run "$root/packages/app/src/tools/pack.velt" -- web) > "$top/pack.txt" 2>&1 || { tail -n 20 "$top/pack.txt"; exit 1; }
grep -A 3 '^Made' "$top/pack.txt"
archive=$app/$(sed -n 's/^Made //p' "$top/pack.txt")
mkdir "$top/there" "$top/elsewhere"; tar -xzf "$archive" -C "$top/there"; made=$(echo "$top"/there/*)
(cd "$made" && find . -type f | LC_ALL=C sort | tr '\n' ' ') > "$top/files.txt"
is "the archive has these files and no other: $(cat "$top/files.txt")" grep -qx './START.txt ./bin/shelf ./share/LICENCES.txt ./share/assets/letter.txt ./share/public/shelf.css ./share/velvet-variant ' "$top/files.txt"
is "no key, no database and no data is in it" none grep -rqF "$secret" "$made"
for name in SHELF_KEYS SHELF_KNOWN SHELF_FILES; do is "START.txt names $name" grep -qx "  $name" "$made/START.txt"; done

# A file where one is found among those that go along: nothing is made, and the archive of before stays.
cp "$archive" "$top/before.tar.gz"; cp "$app/shelf.db" "$app/assets/letter.txt"
is "a database among its files stops it" none sh -c "cd '$app' && velt run '$root/packages/app/src/tools/pack.velt' -- web"
is "and the archive of before is as it was" cmp "$archive" "$top/before.tar.gz"

# What nobody is handed: the server's own files, by any address that might lead to them.
cd "$top/elsewhere"; port=$((20000 + RANDOM % 20000))
env -i "SHELF_PORT=$port" "SHELF_KNOWN=http://localhost:$port" "SHELF_FILES=$made/share/public" "$made/bin/shelf" > "$top/server.txt" 2>&1 &
server=$!
until=$((SECONDS + 30)); until curl -sf "http://localhost:$port/sign-in" > /dev/null; do [ $SECONDS -lt $until ] && kill -0 "$server" || { echo "FAIL it doesn't listen: $(cat "$top/server.txt")"; exit 1; }; sleep 0.2; done
is "it starts from another folder, with nothing but what it is given" curl -sf "http://localhost:$port/shelf.css"
for path in assets/letter.txt letter.txt share/assets/letter.txt ../assets/letter.txt %2e%2e/assets/letter.txt ..%2fassets%2fletter.txt velvet-variant ../velvet-variant START.txt ../../START.txt; do
  curl -s --path-as-is "http://localhost:$port/$path" >> "$top/asked.txt"
done
is "nobody is handed a file that isn't in public/" none grep -qE "a letter of|^store$|WHAT IT HAS" "$top/asked.txt"
kill "$server"; wait "$server" 2> /dev/null || true; server=
if SHELF_FILES=$made/share/public "$root/scripts/limit.pl" 120 node "$root/scripts/web/shelf-walk.mjs" "$made/bin/shelf" > "$top/walk.txt" 2>&1; then echo "ok   the whole walk without scripts: $(grep -c '^ok' "$top/walk.txt") steps"; else cat "$top/walk.txt"; bad=1; fi
exit $bad
