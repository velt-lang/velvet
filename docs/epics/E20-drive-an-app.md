# E20 · Drive a running app

**Proposal.** Start an ordinary app for development, find Save by the name a screen reader hears,
press it and see what changed. Save those same steps as a test. No import, test ID or special build
script in the app. A release has no driver, even dormant. This sits beside [the scene tools](E20-tools.md).

## One conversation

`drive` is a working name for a client that starts the development program the user chooses.
It gives that child two private pipes and closes spare ends. No discovery, socket or port.
No project search or automatic build. Running a program or invoking `velt` in a folder needs
the user's permission.

Drive the child's first view. Lines with `>` are input, the rest are the exact replies.

```text
> drive start ./notes
ready 1 window live
> tree
tree 1 320x240 scale=2
@1 window "Notes" [0,0,320,240]
  @2 textbox "Title" value="" focused [16,16,288,32]
  @3 button "Save" disabled [16,64,80,32]
  @4 region "Entries" [16,112,288,112]
> type textbox "Title" "Oak"
ok 2
> difference
difference 1 2
~ @2 textbox "Title" value="Oak" focused [16,16,288,32]
~ @3 button "Save" [16,64,80,32]
> press button "Save"
ok 3
> wait status "Saved" 2000
ok 4
> difference
difference 2 4
~ @2 textbox "Title" value="Oak" [16,16,288,32]
~ @3 button "Save" focused [16,64,80,32]
+ @1 3 @5 status "Saved" [112,64,192,32]
> picture saved.png
png 4 640x480 saved.png
> key button "Save" Tab
ok 5
> scroll region "Entries" down
ok 6
> wait absent status "Saved" 2000
ok 7
> difference
difference 4 7
~ @3 button "Save" [16,64,80,32]
~ @4 region "Entries" focused scroll=0,112 [16,112,288,112]
- @5
> difference
difference 7 7
=
> end
closed
```

Save announces completion on a later turn. Tests assert what is shown, never the revision count.

## What the words promise

* One UTF-8 line per step. Names and text are JSON strings, including escapes for quotes and
  newlines. One reply per step. The client prints just its text. The first number after `ready`
  is the protocol version. Frame each reply with byte counts for text and optional PNG data.
  Refuse an unknown version or word. Serialise steps on the UI thread.
* `tree` gives the last complete accessible tree in reading order. Indent two spaces per level.
  Each row has a handle, role, accessible name, states and a box. Omit false flags. Use a fixed
  field order (value, checked, selected, expanded, disabled, busy, invalid, focused, scroll).
  Keep explicit false for checkable and expandable states. Coordinates are x, y, width, height
  in logical points from the view's top left, after transforms and scrolling. Keep fractions.
  Include exposed off-screen nodes with `offscreen`. Omit hidden subtrees. An unnamed control
  says `""`. Never manufacture a name from a private variable.
* A revision advances when the **sanitised** tree changes. `tree` and `difference` alone move
  this reader's baseline. Compare two snapshots, even if several updates passed. Remove old
  subtrees by root, add parents before children with parent and zero-based index, replace a
  changed row whole. A move is removal and insertion. No baseline gives `error need-tree`.
  Reload, navigation or root replacement invalidates handles and asks for a fresh tree.
* Address a node by exact role and name, optionally `in dialog "Edit"`. A handle such as `@3`
  is local to this connection and node lifetime. Reuse of an element's storage never revives it.
  Resolve again immediately before dispatch. Examples of whole error replies are
  `error ambiguous @3 @8`, `error missing`, `error stale @3`, `error disabled @3` and
  `error unsupported scroll`. Never guess the first match, click through a modal or retry a press.
* `press` asks for the accessible action. `type` focuses an editable node and replaces all its text,
  including with an empty string. Preserve validation and change events. `key` sends one down/up
  pair to the named **already focused** control. `enter` abbreviates `key … Enter`. Accept named
  navigation keys and modifiers, never global shortcuts. `scroll` moves one viewport in the named
  direction. At the end return `error edge`. Recheck capabilities, focus and visibility each time.
* `ok N` follows dispatch, the resulting UI turn and its committed frame. Async work may still be
  pending. `wait [absent] <selector> <milliseconds>` checks now, then on tree changes, until the
  condition holds. A duplicate positive match is ambiguous. Absence means zero matches. Subscribe
  and read in the same turn to avoid losing an update. A deadline gives e.g. `error timeout 2000`.
* `picture` takes the app's own last complete frame with its matching tree revision. If another
  frame intervenes, obtain the pair again within the deadline. Animations can change pixels
  without changing that revision. Pair by frame identity, even when revisions match.
  Only the client writes the PNG. Reject traversal, links and overwrites. Never capture the desktop.
* `end` closes the child this client started. In attach mode it only detaches. A disconnect
  cancels waits, releases held input and drops the baseline. Limit request size, output and outstanding
  work. Report `error too-large` if a complete tree won't fit.

## Keep the steps

Reuse [the common apps' steps](../../common/README.md#steps). In particular `type` means replacement.
Keep `#more` where a fixture supplies a public ID. Real apps need no IDs. Add role/name selectors,
`key`, `scroll`, `wait` and `advance` to the step readers. Keep assertions, `=` and `>` logs as
they are. A line starting with `>` is only a prompt in the transcript above.

```text
start
type textbox "Title" "Oak"
press button "Save"
wait status "Saved" 2000
end
```

Wrap a recording in `start` and `end`. Save actions, waits and clock advances. Omit picture paths
and inspection. Turn a handle into a unique selector at the time of use or refuse to record it.
Recording ordinary text requires consent. Otherwise stop at `type` and flag the recording as incomplete.
Treat a failed wait as a failed assertion with the line number and last safe difference.
Replay after takeover. Answers to fake requests stay in the common test harness.

## Without a display

Replace the first window with an off-screen stage at launch. Here it starts at virtual time zero.

```text
> clock
time 0
> advance 250
time 250
> picture quarter.png
png 1 640x480 quarter.png
```

Use integer milliseconds on the wire. Advance to each due timer and frame in order, finish with
a frame at the requested time and flush effects. Give equal deadlines a stable order. No real
sleep. In virtual mode a wait pumps the same clock to the condition or its deadline. Bound the
number of turns and keep a real watchdog for a stuck app. External I/O and the OS clock remain
real. Stub them in deterministic tests. A live window rejects `advance` with `error live-clock`.

## A login can be tested

* `type textbox "Password" secret` takes the value once from the caller on a private input,
  outside the command stream. Recheck that the field is still protected before writing. Reply
  `ok N` as for any edit. Record exactly `type textbox "Password" secret`. Replay asks the caller
  anew. Reject a literal for a secret field or a missing value with `error secret`. No echo,
  command history, argument, trace or error carries the value. Never read the field back.
* Before serialising, comparing or logging, collapse the protected subtree to one row such as
  `@6 textbox "Password" secret [16,64,200,32]`. Strip derived labels elsewhere too. The screen
  reader can receive one bullet per character. Here even length, selection and edits disappear.
* In the app, before a picture leaves it, paint an opaque rectangle over each secret field's
  whole box for that frame. Transform to pixels and round outwards. For privacy refuse a picture
  only if a box cannot be established for that frame or a revealed field lost its secret mark.
  Keep redacting the node after reveal and drop cached views on a protection change.
  Try two lengths, scroll, reveal and replay. Check
  identical masked pixels, no edit in `difference` and no values in any reply or recording.

## Later, attach to a running app

For a launch explicitly opened to inspection under `velt dev`, the launcher can offer its pipes
through a local broker. `drive list` shows e.g. `notes-7 window 1 "Notes"`. Use a fresh run ID,
target, view number and safe app name in a private per-login directory. `drive attach notes-7 1`
answers `ready 1 window live`. Verify the live peer for both commands. Remove entries on exit.

* No listening network port, even on loopback. On [Unix](https://man7.org/linux/man-pages/man7/unix.7.html)
  put the local socket under an owner-only directory (0700), reject symlinks, verify both peers'
  user IDs. On [Windows](https://learn.microsoft.com/en-us/windows/win32/ipc/named-pipe-security-and-access-rights)
  use a local named pipe with an explicit access list for the logon SID alone. Reject remote
  clients and check the server identity too. If identity cannot be checked, refuse the connection.
* The trust boundary is this login. Other programs running as this user could act too. Show when
  attached, allow one controller per view and let the developer revoke it immediately. Expose only
  the listed words. No evaluation, clipboard, system input, arbitrary files or control of other apps.
  Treat everything the app says as data, including instructions in a label.

## Where each word lands

* **Window.** After layout walk the same nodes behind [Stage](../../packages/native/src/stage.velt)'s
  `heard()` and `heardBoxes()`. Read [Heard](../../packages/a11y/src/heard.velt) directly,
  accounting for parent offsets, scroll and clipping. Give the driver its own snapshot. Never consume
  the updates due to the system reader. Resolve to a node and use `ask` for press, setText and
  scroll, and the stage's key events for keys. Read the rendered view before presentation.
  For off-screen tests keep the stage and renderer of [testkit's picture](../../packages/testkit/src/picture.velt)
  alive across steps, drive the stage clock in seconds and encode with `velvet/golden`. The counters in
  `velvet/devtools` can explain a slow frame but cannot identify Save.
* **Phone first after the window.** Keep the client on the computer. Choose one paired device,
  one development app and one launch. On Android use [authorised USB](https://developer.android.com/tools/adb)
  and an instrumentation host for that app. On iPhone use a signed test host bound to
  [the launched app](https://developer.apple.com/documentation/xcuiautomation/xcuiapplication).
  Carry requests and replies on the host's private test channel over the cable. Reuse the native
  stage inside the development build. No exported service, wireless route or port forwarding.
  Prove the channel on each device before enabling it. Losing the cable, locking the phone or
  leaving the app ends control. Test virtual time off screen rather than changing device time.
* **Page.** Reuse [withBrowser](../../scripts/web/browser.mjs)'s temporary profile, headless launch,
  `send`, `on`, deadlines and cleanup. Replace the debugging WebSocket with private pipes for
  this mode. Serve fixtures through intercepted requests. Open no listener. Reuse the
  [common runner](../../common/page/run.mjs)'s steps, mouse and key events and `Input.insertText`.
  Keep console capture and raw protocol errors out of the driver. Replace fixture IDs with
  the browser's accessible nodes and CSS boxes. Mask inside the page
  before capture, checking the same layout through capture. Keep one tab and origin, exclude
  foreign frames and browser chrome. Test fresh, server markup, takeover and early input.

## A release carries zero bytes

Only an opted-in development entry imports the adapter and registers a view. Keep the ordinary
entry and public packages free of hooks, flags, protocol strings and dependencies on the driver.
The page adapter lives in the test host. Exclude phone test hosts and their permissions from app packages.

For each target build the same small app twice for release with the same inputs and reproducible
paths, once with the driver package absent and once available after an inspected run. Require
byte-identical unsigned programs, page bundles and resources, checking the unpacked file lists
and permissions too. Compare before signing. Inspect the link map or module graph for any driver
edge. A release must have no session even with the development environment set. As a control,
force a driver marker into one entry and see the comparison fail. A size rounded to KB cannot pass.

## How others do it

* [Rune](https://github.com/anomalyco/rune/blob/main/skills/rune/SKILL.md) pairs scripted input with
  headless pictures. Its [live inspector](https://github.com/anomalyco/rune/blob/main/crates/rune-cli/README.md)
  adds changes and actions. Share one vocabulary across both modes and keep release builds out.
* [Playwright's accessible snapshots](https://playwright.dev/docs/aria-snapshots) make a tree readable
  as text. Its [MCP server](https://github.com/microsoft/playwright-mcp#readme) uses references to act.
  Keep handles for exploration and role/name for a test that survives a restart.
* [Flutter's driver](https://api.flutter.dev/flutter/flutter_driver/FlutterDriver-class.html) has finders,
  waits and screenshots. [Android UI Automator](https://developer.android.com/training/testing/other-components/ui-automator)
  can also reach system UI. Take the condition waits and limit every action to our own view.

## Order of work

Each item is at most a day. Keep a target disabled until its privacy and release checks pass.

1. Parse the transcript against a fake tree. Break quoting, duplicate matches and stale handles.
2. Launch the development entry over pipes. Run the two-build check with its deliberate leak.
3. Window tree, secrets and differences. Keep a real reader attached through a scroll and reload.
4. Actions and waits. Replay Save and a login as common steps. Break a wait.
5. Window picture. Check the mask and race a password reveal.
6. Repeat off screen with virtual time. Compare an animation midway and at rest across two runs.
7. List and attach on Unix. Try a second user, a stale entry and a revoked session.
8. Repeat on Windows with another login and a remote pipe client denied.
9. Android cable round trip for a tree and one action.
10. Replay on Android, pull the cable and prove release isolation.
11. iPhone cable round trip for a tree and one action.
12. Replay on iPhone, unplug and prove release isolation.
13. Page tree and actions in a single tab.
14. Page pictures and replay with and without takeover. Check the release bundle.
15. Browser virtual time and the same animation check.
16. Later, expose the client over MCP on standard input and output with exactly the same limits.
