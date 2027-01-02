#!/usr/bin/env bash
# scripts/velvet-version-test.sh: what velvet-version.pl refuses, what it lets through, and what it writes, in a small repository of its own.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1; script=$PWD/scripts/velvet-version.pl
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
bad=0
new() { # A workspace with one member, and one app outside of it.
  rm -rf "$work/r"; mkdir -p "$work/r/apps/inside" "$work/r/apps/outside"; cd "$work/r" || exit 1
  printf '%s\n' 'export const workspace: Workspace = {' '  members: ["packages/*", "apps/*", "!apps/outside"],' '  version: "0.1.0",' '};' > velt.workspace.velt
  app inside workspace workspace; app outside 0.3.0 ^0.1.0
}
app() { printf '%s\n' 'export const pkg: Package = {' "  name: \"$1\"," "  version: \"$2\"," "  dependencies: { \"velvet/native\": \"$3\", other: \"^7.0.0\" }," "  devDependencies: { \"velvet/gpu\": \"${4:-$3}\" }," '};' > "apps/$1/package.velt"; }
shared() { # What two apps share: no member, and nothing of Velvet in it.
  mkdir apps/shared; printf '%s\n' 'export const pkg: Package = {' '  name: "shared",' '  version: "0.1.0",' '};' > apps/shared/package.velt
  sed -i.bak 's#"!apps/outside"#"!apps/outside", "!apps/shared"#' velt.workspace.velt
}
is() { # <what> <exit code> <a part of what is said> [argument …]
  local what=$1 want=$2 part=$3 said code; shift 3
  said=$(perl "$script" "$@" "$work/r" 2>&1); code=$?
  if [ $code = "$want" ] && [[ $said == *"$part"* ]]; then echo "ok   $what"; else echo "FAIL $what: exit $code, \"$said\""; bad=1; fi
}
has() { if grep -qF -- "$2" "$1"; then echo "ok   $3"; else echo "FAIL $3: $(cat "$1")"; bad=1; fi; }
new; is "one number everywhere" 0 'Velvet 0.1.0, and 1 apps'
new; app outside 0.3.0 ^0.1.0 ^0.2.0; is "an app that asks for another in one place" 1 'apps/outside/package.velt asks for ^0.2.0, and Velvet is 0.1.0'
new; app inside 0.1.0 ^0.1.0; is "an app that names Velvet by version and is a member" 1 '"!apps/inside" among its members'
new; app outside 0.3.0 workspace; is "one that is left out and doesn't" 1 'apps/outside is left out of velt.workspace.velt, and asks for "velvet/native" as a member would'
new; app outside 0.3.0 ^0.1.0 workspace; is "one that does, but for one of its packages" 1 'and asks for "velvet/gpu" as a member would'
new; app outside workspace ^0.1.0; is "one whose own number is the workspace's" 1 'and asks for version as a member would'
new; app outside 0.3.0 ^0.1.0; sed -i.bak 's#other: "^7.0.0"#other: "workspace"#' apps/outside/package.velt; is "one that asks so for what isn't Velvet's" 1 'and asks for other as a member would'
new; shared; is "one that is left out and needs nothing of Velvet" 0 'Velvet 0.1.0, and 1 apps'
is "its folder is among them, as an app needs it" 0 $'apps/outside\napps/shared' --apps
new; echo '  dependencies: { "velvet/native": "^0.0.9" },' > README.md; is "a README that is older" 1 'README.md asks for ^0.0.9, and Velvet is 0.1.0'
is "and gets the new number too" 0 'Velvet is 0.2.0 now' --set 0.2.0; has README.md '"velvet/native": "^0.2.0"' "which it has then"
new; mkdir -p docs scripts/outside/start/1 scripts/outside/caption
guide() { echo "  dependencies: { \"velvet/web\": \"$2\", \"velt/net/http/server\": \"^0.1.0\" }," > "$1"; }
guide docs/start.md ^0.1.0; guide scripts/outside/start/1/package.velt ^0.1.0; guide scripts/outside/caption/package.velt ^0.0.9
is "a guide's package that is older" 1 'scripts/outside/caption/package.velt asks for ^0.0.9, and Velvet is 0.1.0'
is "and all of the guides get the new number" 0 'Velvet is 0.2.0 now' --set 0.2.0
for it in docs/start.md scripts/outside/start/1/package.velt scripts/outside/caption/package.velt; do has "$it" '"velvet/web": "^0.2.0", "velt/net/http/server": "^0.1.0"' "$it has it, and Velt's server keeps its own"; done
new; rm -r apps/outside; is "one that is left out and gone" 1 "leaves out apps/outside, which isn't there"
new; app inside 0.1.0 ^0.2.0; is "their folders alone, whatever they ask for" 0 $'apps/inside\napps/outside' --apps
new; is "a new number" 0 'Velvet is 0.2.0 now, also for 1 apps' --set 0.2.0
has velt.workspace.velt 'version: "0.2.0",' "the workspace has it"
has apps/outside/package.velt '"velvet/native": "^0.2.0", other: "^7.0.0"' "the app asks for it, and for others as before"
has apps/outside/package.velt '"velvet/gpu": "^0.2.0"' "also for its tests"
has apps/outside/package.velt 'version: "0.3.0"' "its own number stays"
has apps/inside/package.velt '"velvet/native": "workspace"' "a member stays as it is"
new; is "what is no number" 255 'is no number' --set 0.2
exit $bad
