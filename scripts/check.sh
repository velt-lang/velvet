#!/usr/bin/env bash
# scripts/check.sh [--full]: what a change must pass before it is merged: format, no OS's code outside
# its place, no file too long, every package's tests (they build and type-check it), the apps' builds.
# --full: also proves the tests can fail (scripts/mutate.sh), looks into built programs, and checks the types of whole packages, with what
# no test and no app reaches (velt check, some half an hour). Whoever makes a round runs that once. With WEB=1 it also builds a game for a browser
# and has it played there.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
bad=0
step() { local name=$1; shift; if "$@"; then echo "ok   $name"; else echo "FAIL $name"; bad=1; fi; }
format() { velt fmt packages apps common --check; }
# In the built programs too: the small one that has the app's end, an app, and the code editor, which has the other end.
no_editor() {
  LIMIT="${LIMIT:-1200}" scripts/dev.sh build code || return 1
  scripts/limit.pl "${LIMIT:-600}" velt build packages/tune/bench/live-app.velt -o target/live-app || return 1
  scripts/no-editor.sh target/live-app apps/hello/target/velt/hello apps/code/target/velt/code
}
step format format
step "macOS code in its place" scripts/os-code.sh mac
step "Windows code in its place" scripts/os-code.sh windows
step "Linux code in its place" scripts/os-code.sh linux
step "code out of its place is found" scripts/os-code-test.sh
step "breaks match the code" scripts/breaks.pl
step "each break once" scripts/rows-once.pl
step "one that stands twice is found" scripts/rows-once-test.sh
step "file sizes" scripts/file-sizes.pl
step "file sizes are checked" scripts/file-sizes-test.sh
step "scripts that an old bash reads" scripts/old-bash.sh
step "a new word is told of" scripts/old-bash-test.sh
step "no folder of its own, no further" scripts/new-folder.pl
step "a script that goes on is told of" scripts/new-folder-test.sh
step "one wgpu-native for C and Rust" scripts/same-headers.sh
step "other headers are told of" scripts/same-headers-test.sh
step "one compiler for both programs of the castle's page" scripts/web/castle-page-test.sh
step "the castle's page begins, and tells how the stones fall" node --test apps/castle/tests/start.test.mjs apps/castle-fall/tests/fall.test.mjs
step "packages in their layers" scripts/layers.pl
step "layers are checked" scripts/layers-test.sh
step "no cast to a function type in the framework" scripts/function-casts.pl
step "such casts are found" scripts/function-casts-test.sh
step "no code asks which system it is on" scripts/asks-system.pl
step "who asks is found" scripts/asks-system-test.sh
step "no new any in the packages" scripts/any.pl
step "a new one is found" scripts/any-test.sh
step "a server takes in no proxy" scripts/server-needs.pl
step "one it takes in is found" scripts/server-needs-test.sh
step "one commit for Velt" scripts/velt-rev.pl
step "another commit is told of" scripts/velt-rev-test.sh
step "velvet/native's small modules are small" scripts/small-doors.pl
step "a page has what is asked of it" scripts/web/host-modules.pl
step "what it lacks is told of" scripts/web/host-modules-test.sh
step "a page's mixer is made of our C" scripts/sound-web.sh --check
step "a page's files as its server gives them" node --test --test-reporter=dot scripts/web/serve-test.mjs
step "one number for Velvet" scripts/velvet-version.pl
step "another number is told of" scripts/velvet-version-test.sh
step "others' licences go along with a package" perl scripts/publish/notices.pl
step "what is published wrongly is told of" scripts/publish-rehearsal-test.sh
step "the lists of styles and components are the code's" scripts/lists.pl --check
step "another list is told of" scripts/lists-test.sh
step "the docs' example is the one that runs" scripts/docs-example.sh
step "another one is told of" scripts/docs-example-test.sh
step limits scripts/limit-test.sh
step "what breaks tell" scripts/mutate-test.sh
step "what doesn't build" scripts/dev-test.sh
step "traps are told of" scripts/bare-traps-test.sh
step "a page is built into its folder again" scripts/web/build-page-test.sh
step "no app lets an editor in" scripts/no-editor.sh
step "an editor let in is told of" scripts/no-editor-test.sh
if [ "$(uname -s)" = Linux ]; then step "what isn't packed" scripts/package-test.sh; fi
step "what is packed for Windows" scripts/package-windows-test.sh
step "what is packed for a Mac" scripts/package-mac-test.sh
step tests scripts/dev.sh test
step builds scripts/dev.sh build hello bench gallery
step "used from outside" scripts/outside-test.sh
step "a guide's trial publishes nowhere else" scripts/outside/start-test.sh
step "a guide shows all that its steps change" scripts/outside/steps-test.sh
step "bytes are plain with models" scripts/plain-bytes.sh
step "no array is a view" scripts/no-views.sh
step "what a release leaves out" scripts/released.sh
step "the gallery tuned" scripts/tune.sh test
if [ "${1:-}" = --full ]; then
  step "no built app lets an editor in" no_editor
  # (Into a registry of this machine alone; docs/epics/E15-publish-day.md.)
  step "all published, in a rehearsal" scripts/publish-rehearsal.sh
  # (The one that this has built.)
  step "the code editor starts" scripts/starts.sh apps/code/target/velt/code
  # (After tune.sh, which makes files that one of them needs.)
  step "every file's types" env LIMIT="${LIMIT:-1200}" scripts/dev.sh check
  # (In a browser, as the apps of outside-test.sh: with WEB=1.)
  [ "${WEB:-}" != 1 ] || step "a game's page, played by fingers and at a desk" scripts/web/lamplight-page.sh
  step mutations scripts/mutate.sh
fi
exit $bad
