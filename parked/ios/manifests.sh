#!/usr/bin/env bash
# parked/ios/manifests.sh <command…>: runs the command with what gpu, platform and text take on an iPhone in their manifests (manifests.patch), and
# takes it out again after, also when the command fails or is stopped. The Velt this repository is pinned to refuses a manifest with `ios` in it, on
# every system, so those parts can't stand there yet; a Velt that builds for the iPhone needs them.
set -euo pipefail
[ $# -gt 0 ] || { echo "usage: manifests.sh <command…>" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd) top=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
git -C "$top" apply --check "$here/manifests.patch" || { echo "manifests.sh: the patch doesn't fit the manifests (or is in them already)" >&2; exit 1; }
git -C "$top" apply "$here/manifests.patch"
trap 'git -C "$top" apply -R "$here/manifests.patch"' EXIT
trap 'exit 130' INT TERM HUP
"$@"
