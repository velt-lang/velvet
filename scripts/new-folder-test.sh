#!/usr/bin/env bash
# scripts/new-folder-test.sh: new-folder.pl tells of a script that goes on without a folder of its own, in each form in which one was written, and of none that ends.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d) || exit 1; trap 'rm -rf "${work:?}"' EXIT
# <told|fine> <with set -e: yes|no> <line>
case_of() {
  { echo '#!/usr/bin/env bash'; [ "$2" = no ] || echo 'set -euo pipefail'; printf '%s\n' "$3"; } > "$work/one.sh"
  local said=told; "$here/new-folder.pl" "$work/one.sh" > /dev/null 2>&1 && said=fine
  [ "$said" = "$1" ] || { echo "new-folder-test: $said, and it should be $1 (set -e: $2): $3"; bad=1; }
}
bad=0
while IFS='|' read -r what ends line; do case_of "$what" "$ends" "$line"; done << 'END'
told|no|work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
fine|yes|work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
fine|no|work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
fine|no|log=$(mktemp) || { echo "no file" >&2; exit 1; }
fine|no|tmp=$(mktemp -d) && [ -n "$tmp" ] || exit 1
fine|no|if [ $# = 0 ]; then top=$(mktemp -d) || stop "no folder"; fi
told|no|if [ $# = 0 ]; then top=$(mktemp -d); fi
told|no|work=$(mktemp -d) || true
told|no|work=$(mktemp -d) || exit 1; copies=$(mktemp -d)
fine|no|work=$(mktemp -d) || exit 1; copies=$(mktemp -d) || exit 1
told|yes|tmp=$(cd "$(mktemp -d)" && pwd -P)
told|no|tmp=$(cd "$(mktemp -d)" && pwd -P) || exit 1
told|yes|export work=$(mktemp -d)
told|yes|local copy=$(mktemp -d)
told|yes|work=`mktemp -d`
told|no|copy=$(mktemp -d "$work/XXXXXX"); cp a "$copy/"
fine|yes|app=$out/one.app tmp=$(mktemp -d)
fine|no|# work=$(mktemp -d)
END
# `set -e` counts from where it stands.
printf '%s\n' 'work=$(mktemp -d)' 'set -e' > "$work/late.sh"
"$here/new-folder.pl" "$work/late.sh" > /dev/null 2>&1 && { echo "new-folder-test: a set -e that comes later is taken"; bad=1; }
# The two scripts that lost it inside a `cd`, and would have deleted the folder that they were started in: their own lines, from the mktemp to the trap, with a
# mktemp that fails and an `rm` that only writes down what it is given.
mkdir "$work/without"; printf '#!/bin/sh\nexit 1\n' > "$work/without/mktemp"; printf '#!/bin/sh\necho "$@" >> "%s/deleted"\n' "$work" > "$work/without/rm"
chmod +x "$work/without/mktemp" "$work/without/rm"
for script in live-chain web-package-test; do
  lines=$(sed -n '/^[^#]*\$(mktemp/,/trap/p' "$here/$script.sh")
  [[ $lines == *trap*rm* ]] || { echo "new-folder-test: $script.sh has no such lines any more"; bad=1; }
  (cd "$work" && PATH="$work/without:$PATH" bash -c "set -euo pipefail; $lines") > /dev/null 2>&1
done
[ ! -e "$work/deleted" ] || { echo "new-folder-test: deleted without a folder of its own: $(cat "$work/deleted")"; bad=1; }
exit $bad
