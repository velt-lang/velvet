#!/usr/bin/env bash
# scripts/plain-bytes.sh: that a model's class reaches no pixels. When a value of some class goes through `any` ANYWHERE in a program,
# the compiler counts with a view of each kind of list that the class can reach through its fields; with `u8[]` among them, every loop
# over bytes in the whole program asks at each one which kind it has, also those that decode images (under Cranelift: a quarter more
# for the start of saltlight's city). Velt's fault, #7515: this goes when that is mended. No test can see it, the program's symbols can.
# Looked at is one small program with models, in which nothing else brings it. (The gallery, the bench and the city with its
# figures of F3 have it by other ways.)
set -euo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
if ! command -v nm > /dev/null; then echo "plain-bytes.sh: not looked at, for there is no nm here"; exit 0; fi
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
(cd apps/neon && ../../scripts/limit.pl "${LIMIT:-400}" velt build tools/cost.velt -o "$out/program") > "$out/log" 2>&1 || { tail -n 20 "$out/log"; exit 1; }
nm "$out/program" > "$out/names"
if ! grep -q 'ArrayView_' "$out/names"; then
  echo "plain-bytes.sh: no view of any list in the program: its symbols have other names now, so this tells nothing"; exit 1
fi
if grep 'ArrayView_3cu8_3e' "$out/names"; then
  echo "A list of bytes can be a view in a program with models. Look for a new field of Model, or of what it has, that leads to a"
  echo "u8[] (as late.velt's Filled does), and keep functions there in its place."; exit 1
fi
