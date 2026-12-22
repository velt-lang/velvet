#!/usr/bin/env bash
# scripts/check.sh [--full]: what a change must pass before it is merged: format, no OS's code outside
# its place, every package's tests (they build and type-check it), the apps' builds.
# --full: also proves the tests can fail (scripts/mutate.sh, about a minute).
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
bad=0
step() { local name=$1; shift; if "$@"; then echo "ok   $name"; else echo "FAIL $name"; bad=1; fi; }
format() { velt fmt packages apps --check; }
# Apple's headers and frameworks belong in native/mac folders and package manifests only.
apple() { ! grep -rnE '#import|<(Cocoa|Metal|CoreText|QuartzCore)/|objc_msgSend' packages apps \
  --include='*.velt' --include='*.c' --include='*.h' --include='*.m' --exclude-dir=mac --exclude-dir=target; }
step format format
step "OS code in its place" apple
step tests scripts/dev.sh test
step builds scripts/dev.sh build hello bench
[ "${1:-}" = --full ] && step mutations scripts/mutate.sh
exit $bad
