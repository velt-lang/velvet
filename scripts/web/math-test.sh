#!/usr/bin/env bash
# Build packages/math's unchanged tests with scripts/web/test.velt in place of velt/test.
set -euo pipefail
here=$(cd "$(dirname "$0")/../.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/packages/math/src" "$tmp/packages/math/tests" "$tmp/scripts/web"
cp "$here/packages/math/src/"*.velt "$tmp/packages/math/src/"
cp "$here/packages/math/tests/random.velt" "$tmp/packages/math/tests/random.velt"
cp "$here/scripts/web/test.velt" "$tmp/scripts/web/test.velt"
sed 's|"velt/test"|"../../../scripts/web/test"|' "$here/packages/math/tests/math.test.velt" > "$tmp/packages/math/tests/math.test.velt"
printf '\nimport { run } from "../../../scripts/web/test";\n\nfunction main() {\n  run();\n}\n' >> "$tmp/packages/math/tests/math.test.velt"
exec "$here/scripts/web-test.sh" "$tmp/packages/math/tests/math.test.velt"
