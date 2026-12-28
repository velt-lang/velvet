#!/usr/bin/env bash
# Kept for the first package; the general entry point is web-package-test.sh.
set -euo pipefail
here=$(cd "$(dirname "$0")/../.." && pwd)
"$here/scripts/web-package-test.sh" math
