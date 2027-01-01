#!/usr/bin/env bash
# scripts/old-bash.sh [file …]: the scripts run on bash 3.2, which is all a Mac has: none writes what came with bash 4 (${x^^}, ${x,,},
# declare -A, mapfile, readarray). Says where one does; all scripts that Git knows when no file is named. Comments may name them.
set -uo pipefail
cd "$(dirname "$0")/.."
if [ $# -gt 0 ]; then files=("$@"); else
  files=(); while read -r f; do files+=("$f"); done < <(git ls-files -- '*.sh' 'scripts/hooks/*' | grep -vxE "scripts/old-bash(-test)?\.sh")
fi
found=$(grep -nE '\$\{[A-Za-z_0-9@*!]+(\[[^]]*\])?(\^|,)|declare +-[a-zA-Z]*A|(^|[^a-zA-Z_])(mapfile|readarray)([^a-zA-Z_]|$)' "${files[@]}" /dev/null | grep -vE '^[^:]+:[0-9]+:[[:space:]]*#')
[ -z "$found" ] && exit 0
echo "only bash 4 and later reads these, and a Mac has 3.2:"
echo "$found" | cut -c1-200
exit 1
