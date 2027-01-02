#!/usr/bin/env bash
# scripts/web/castle-page-test.sh: both programs of the castle's page are built by the same compiler, whatever the shell that asks for it has said. In a small
# repository of its own, with a `velt` that says which one it was told to be and builds nothing.
set -uo pipefail
here=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
mkdir -p "$work"/{bin,velt/links,scripts/web,apps/castle,apps/castle-fall/src} || exit 1
cp "$here/scripts/env.sh" "$here/scripts/web-app.sh" "$work/scripts/"; cp "$here/scripts/web/castle-page.sh" "$work/scripts/web/"
echo 'commit=abcd1234' > "$work/scripts/framework-toolchain.sh"; echo "$work" > "$work/velt/links/velvet-abcd"
printf '  name: "castle",\n' > "$work/apps/castle/package.velt"; : > "$work/apps/package.local.velt"
for name in worker host fall; do : > "$work/apps/castle-fall/src/$name.mjs"; done
cat > "$work/bin/velt" << 'END'
#!/usr/bin/env bash
echo "${VELT_TOOLCHAIN:-none} $*" >> "$CALLS"
out=${!#}
case "$out" in *.wasm) for name in program.wasm velt_web.mjs velt_threads.mjs; do : > "${out%/*}/$name"; done;; esac
END
cat > "$work/bin/node" << 'END'
#!/usr/bin/env bash
mkdir -p "$4"; : > "$4/program.wasm"
END
chmod +x "$work/bin/velt" "$work/bin/node"
bad=0
# <name> <the compiler that both are to be built by> [variables that the shell has …]
is() {
  local name=$1 by=$2; shift 2
  : > "$work/calls"
  env -u VELT_TOOLCHAIN -u VELVET_TOOLCHAIN CALLS="$work/calls" VELT_HOME="$work/velt" PATH="$work/bin:$PATH" "$@" bash "$work/scripts/web/castle-page.sh" > "$work/said" 2>&1
  local got=$?
  if [ $got = 0 ] && [ "$(grep -c "^$by build " "$work/calls")" = 2 ] && [ "$(wc -l < "$work/calls" | tr -d ' ')" = 2 ]; then echo "ok   $name"
  else echo "FAIL $name: exit $got"; cat "$work/calls" "$work/said"; bad=1; fi
}
is "a shell that has said nothing" velvet-abcd
is "one in which another compiler is chosen by hand" another VELVET_TOOLCHAIN=another
is "one that has the name of the installed one" velvet-abcd VELT_TOOLCHAIN=installed
exit $bad
