#!/usr/bin/env bash
# common/run/same-reader.sh: steps.mjs and steps.velt read every step of every common app alike.
cd "$(dirname "$0")/../.." || exit 1
mkdir -p target/common
velt run common/run/dump.velt common/apps > target/common/read.velt.txt && node common/run/dump.mjs > target/common/read.mjs.txt &&
  diff target/common/read.velt.txt target/common/read.mjs.txt && echo "$(wc -l < target/common/read.mjs.txt) steps read alike"
