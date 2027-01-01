#!/usr/bin/env bash
# scripts/rename/after.sh: after rename.pl: sets the files' form anew, as a line with a name is shorter or longer now, and writes the lock file.
set -euo pipefail
cd "$(dirname "$0")/../.."; source scripts/env.sh
# (env.sh wrote this once, with the old name in it. Git doesn't know it.)
rm -f apps/package.local.velt; source scripts/env.sh
velt fmt packages apps
velt install
