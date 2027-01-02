# E44: several windows of one app (a plan)

**Folder:** `packages/native` and `packages/platform`, one line in `packages/app` (the app's settings) and one place in `packages/native-router`. **Status:** a plan. Nothing of it is
built, and it is for after the next release. **Stands on:** the router in a window ([E38](E38-router.md)), and a window's own history and links.

**The question:** an iPad, an Android tablet and every desk can show one app in two windows, a list in one and a note in the other. What does an app write for that, and what
of ours has to change? **The answer:** a window begins at an address of the app. The app says once that it may have several, and opens one by the address of a page. It is one
program with one store of data; each window has its own tree, its own router and its own way back. Where a system has one window, the same line goes to the page.

**Done when:** a small app of notes opens a note in a second window on a Mac, Windows, Linux, an iPad and an Android tablet, a change in one is seen in the other, both are
there again after the system ended the app, and the same source runs on an iPhone and in a browser without asking where it is.

## How others do it

| Who | How | What we take, and what not |
|---|---|---|
| Apple, [`WindowGroup`](https://developer.apple.com/documentation/swiftui/windowgroup) | The group is a template. "Every window in the group maintains independent state." `openWindow(value:)` takes a small value, as an id; a window that shows an equal one comes to the front in place of a new one. The value is kept, and given again when the window is restored | All four. Our value is the page's address, which every page has already |
| Apple, [scenes](https://developer.apple.com/documentation/uikit/supporting-multiple-windows-on-ipad) | `UIApplicationSupportsMultipleScenes` in the app's settings; the app or the user asks for a scene, also by dragging something to the edge. [`supportsMultipleScenes`](https://developer.apple.com/documentation/uikit/uiapplication/supportsmultiplescenes) is false where the system doesn't allow it. Each scene [keeps its own state](https://developer.apple.com/documentation/uikit/restoring-your-app-s-state) | The setting, and that the system is asked while the app runs, not guessed by its name. Dragging out comes later |
| Android, [several instances](https://developer.android.com/develop/ui/views/layout/support-multi-window-mode#multi-instance) | Each window is a task with its own activity, [in one process](https://developer.android.com/guide/components/processes-and-threads) unless the app says otherwise. `FLAG_ACTIVITY_LAUNCH_ADJACENT` asks for the place beside this one and promises nothing. A property tells the system to offer "new window". By [`FLAG_ACTIVITY_NEW_DOCUMENT`](https://developer.android.com/guide/components/activities/recents) a task with the same data comes to the front, unless `MULTIPLE_TASK` is there too | The same two ways to open, and the property. The app never chooses "beside": the system does |
| Browsers, [`window.open`](https://developer.mozilla.org/en-US/docs/Web/API/Window/open) | A tab is opened by an address, in answer to a press, one for each. It may be refused. Tabs share no memory: they have one storage and [a channel for messages](https://developer.mozilla.org/en-US/docs/Web/API/Broadcast_Channel_API) | The address. Not the tab: a second one of a drawn app is a second program, with a second copy of the data |
| Flutter, [windows on a desk](https://flutter.dev/blog/desktop-windowing-apis) (an experiment) | All windows are in one tree of widgets, so what is provided above reaches them all | One store for all. Not one tree: a window ends alone, and what fails in one leaves the other standing |

## What an app writes

Once, in `app.config.velt`: `windows: "several"`. Without it an app has one window, as today, on every system. Then where somebody opens one:

```tsx
const win = useWindow();
<Button onPress={() => win.open(note.to({ id: "7" }).href)}>In a window of its own</Button>
```

- **Nothing else.** `run(options, app)` stays: `app` is a function already, and is called once for each window. The router in it begins at the window's address, as it does for
  an address that opens the app, with the pages under it that one would have come by.
- **The system opens one as well:** "new window" of a Mac's menu, of an iPad or of a launcher. That one begins where the app begins.
- `open` **works only for an address in the app**, by the rules of `href` (`linkKind`). Another is refused, as by a link.
- Title, size, closing, `beforeClose`, `onBack` and `paused` are those of the window one is in already. `run` is over when none is left.

## What is shared, and what is each window's own

| The app's, one for all | Each window's own |
|---|---|
| what a module holds, and stores made by `inject` without a provider | the tree of components and every signal in it |
| `persist`: settings and data, made once at the top of a module | the router, its history and the pages it keeps; without one `useWindow().history` |
| the clipboard, the system's wishes (less motion, text size) | size, title, scale, `narrow` and touch or mouse, so also how the kit looks |
| fonts, images that are loaded, the graphics card (step 1 tries that) | focus, selection, open dialogs, toasts, a drag, undo in a field |

So a note that is changed in one window changes in the other with no word from the app: both read one signal. An address from outside goes to one window: one that shows it, else the
one that was used last.

**What is kept.** For each window its address, and on a desk its place. When the system ends the app, its windows come back at their addresses. When the user closes one, it is forgotten; when
the user quits the app, they come back where the system does that for its own programs. Nothing else is promised: a text that is half written belongs into the app's data, as today.
Later perhaps `useWindow().kept(…)` for a window's own settings, beside `persist`, never in it.

## What a system can't

| | Several windows | What `open` does | Not there |
|---|---|---|---|
| Mac, Windows | yes | a window | |
| Linux | yes | a window | under Wayland no program says where a window is, so its place isn't kept |
| iPad | yes, when the setting is there | asks the system, which may say no: then it goes to the page | size and place are the user's |
| Android tablet, a fold | yes | the same | closing the fold may end one of two; it comes back at its address |
| iPhone | no | goes to the page, and back leads back | |
| Android phone | side by side, when the user wants it | goes to the page all the same | a second task would fill the screen, and back in it would leave the app |
| a window in a browser | one for each page | goes to the page | a tab beside it would be a second program |

`open` gives nothing back that an app has to look at. `win.opensWindows` says whether there would be a window, for an app that wants to leave the button out.

## Two questions that are open

1. **May two windows show the same page?** Recommended: **yes.** Two places in one long list is a good reason for a second window, and to forbid it an app would need a rule for each link that is pressed. `open`
   brings a window forward that is at that address already, as Apple's and Android's do, and `open(address, { anew: true })` makes another.
2. **Does an app open a window by a page's address, and does that go to the page on a phone and in a browser?** Recommended: **yes.** An address is what every system above can keep, hand over and
   restore, and the app needs no second way for a phone. The price: a window can't show something that has no address. Who wants that gives it a page.

## The steps

Each is a pull request or a few, and each leaves one window as it was. Small: one file or two. Middle: one package. Large: several packages and a system's own code.

| | What | Size |
|---|---|---|
| 1 | **One loop, several stages.** What `run` has once becomes one for each window: the app that starts, who is told that a picture is due (`onSchedule`, `onTurn`), what belongs to the window in front. First a trial with two bare windows on one graphics card: memory, and a picture's time while both move | large |
| 2 | **`open` on a desk**, with the address handed to the router, a window that is there brought forward, and `run` over with the last one. Tests with two hidden windows: a change is seen in both, each goes back by itself, one that fails or closes leaves the other | middle |
| 3 | **What is kept:** address and place of each, and back again at the next start | small |
| 4 | **`open` where there is one window:** phones and browsers go to the page. After this an app may use it everywhere | small |
| 5 | **iPad:** the setting, a scene for each window in place of the one view, asking the system, each scene's address kept by it | large |
| 6 | **Android:** the same with an activity for each window, a launch mode that allows a second, and the property for "new window" | large |
| 7 | **By hand:** "new window" in a Mac's menu, a link opened with the middle button or Ctrl, something dragged out to the edge. Then a page of the gallery, and the docs | middle |

1 to 4 are of use by themselves. 5 and 6 need a real tablet each, and can come in either order.

**What stands in the way today** (read, not tried): a phone's host holds one window and refuses a second (`packages/platform/native/phone/host.c`), though the calls in `host.h` have a window's number
already, and an iPhone's and an iPad's app begins by scenes already; `UIApplicationSupportsMultipleScenes` is written as false (`packages/app/src/ios-plist.velt`); `packages/native/src/window.velt` keeps one app that starts, and `onSchedule` one
listener. Nothing in the public names is in the way: each step adds, and none takes away.
