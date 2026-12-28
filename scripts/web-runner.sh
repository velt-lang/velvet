#!/usr/bin/env bash
# scripts/web-runner.sh: opens the browser host without a window and checks its ready handshake.
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd)
port=${VELVET_WEB_PORT:-8765}
browser=${BROWSER:-chromium}
tmp=$(mktemp -d)
server=0
finish() {
  if [ "$server" -gt 1 ]; then kill "$server" 2>/dev/null || true; fi
  rm -rf "$tmp"
}
trap finish EXIT

python3 -m http.server "$port" --directory "$here/apps/web/page" >"$tmp/server" 2>&1 &
server=$!
[ "$server" -gt 1 ] || { echo "web runner: server did not start" >&2; exit 1; }
curl --fail --silent --show-error --retry 20 --retry-delay 0.1 "http://127.0.0.1:$port/" >/dev/null
"$here/scripts/limit.pl" "${LIMIT:-60}" "$browser" --headless=new --disable-gpu --no-first-run \
  --user-data-dir="$tmp/profile" --dump-dom "http://127.0.0.1:$port/" >"$tmp/page" 2>"$tmp/browser"
grep -q 'data-ready="true"' "$tmp/page" || { cat "$tmp/browser" >&2; echo "web runner: page did not become ready" >&2; exit 1; }
