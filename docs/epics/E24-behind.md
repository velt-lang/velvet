# E24 · Work while the app is out of sight

A section of [Phones](E24-phones.md), still a plan. Can a phone prepare a
thumbnail while a page scrolls? Yes, by the same rule as on the desktop.
Use `spawn` with a worker chosen by `velvet/threads`, release the choice on
success or failure and take the result back on the first thread. With only
one worker, split long work into small pieces. Tasks and workers have run
against Android's own C library. We have yet to try them on a real Android
phone or an iPhone.

Can that worker finish saving a notebook after the user locks the phone?
**The system may stop the whole process.** Save the edit durably first.
Let another turn send it. When the app next opens it can pick up unsent
edits even if the phone never gave it that turn.

## What Field Notes writes

The proposed `velvet/background` is optional. The program registers the
work it knows how to do at start, before deciding whether to show a page.
It can start to do one job without ever opening a notebook on screen.

```ts
import { behind } from "velvet/background";

behind.handle("send", sendPending);
behind.handle("refresh", refreshPages);

// After saving the edit and its place in the outbox together.
await behind.finish("send");

// When the reader turns on automatic refresh.
await behind.repeat("refresh", { atLeastSeconds: 3600 });

// When the reader turns it off.
await behind.cancel("refresh");
```

| Call | What the app can count on |
|---|---|
| `handle(name, work)` | A named function for one short piece of work. It receives a cancellation signal and returns a promise of `"done"` or `"retry"`. Unknown or twice registered names are errors. |
| `finish(name)` | Ask to run pending work once. Start while still in front if possible. It may have to finish on another launch. |
| `repeat(name, options)` | Ask for another opportunity from time to time. The interval is a lower bound between attempts. No fixed hour, upper bound or guarantee of a wake. |
| `cancel(name)` | Withdraw the request and signal any running attempt. Work already committed still counts. |

Awaiting a request means it was recorded. Report separately whether the
system accepted it or it must wait for the next launch. An error writing
the request rejects the call. A handler gets no live page, closure from a
previous run or access to a window. It opens the app's own store. The
outbox keeps the account and edit id. Check the account is still current
and make another delivery of the same edit harmless.

Keep one pending record per name. A second request while running marks
more work due. Finish only the revision taken at the start. Give each
attempt a fresh number so a late answer cannot clear a newer request.
Serialise attempts, checkpoint between items and back off on failure.
A throw is a failed attempt. After interruption or a crash reconcile
pending work on the next launch. A periodic request survives a successful
turn until cancelled. Do not replay a missed hour a dozen times.

On a desktop use the same records, workers and cancellation. The app can
keep working behind another window while its process lives. After exit
the next ordinary launch picks up due work. No service is installed.

## What gives the program a turn

| Need | iPhone and iPad | Android |
|---|---|---|
| Finish a short piece already under way | Ask for [extra time](https://developer.apple.com/documentation/uikit/extending-your-app-s-background-execution-time) with `beginBackgroundTask` when starting it. End each grant once, including on expiry. | There is no matching grace period to rely on. A [cached process](https://developer.android.com/guide/components/activities/process-lifecycle) can disappear. Record unfinished work and ask for a job. |
| Refresh when allowed | [BGTaskScheduler](https://developer.apple.com/documentation/backgroundtasks/choosing-background-strategies-for-your-app) chooses when. Use a short `BGAppRefreshTask`. Reserve `BGProcessingTask` for explicitly declared heavier work later. | [JobScheduler](https://developer.android.com/reference/android/app/job/JobScheduler) with a [JobService](https://developer.android.com/reference/android/app/job/JobService) fits E24's host without AndroidX. Use a one-off job with [minimum latency](https://developer.android.com/reference/android/app/job/JobInfo.Builder#setMinimumLatency(long)). |
| Keep doing something the person knows about | [Background modes](https://developer.apple.com/documentation/xcode/configuring-background-execution-modes) have specific purposes such as playing audio and tracking a route. | A [foreground service](https://developer.android.com/develop/background-work/services/fgs) has a notification, a purpose and [limits on starting it](https://developer.android.com/develop/background-work/services/fgs/restrictions-bg-start). |
| Let the system move a large file | Use a [background URLSession](https://developer.apple.com/documentation/foundation/downloading-files-in-the-background). Reconnect to the same session by id after a relaunch and finish handling its events. | [DownloadManager](https://developer.android.com/reference/android/app/DownloadManager) can take an HTTP download. Choose [by the kind of transfer](https://developer.android.com/develop/background-work/background-tasks/data-transfer-options) for uploads and work started by the user. |
| New content at the server | A [background push](https://developer.apple.com/documentation/usernotifications/pushing-background-updates-to-your-app) may be delayed, combined or dropped. A delivered one gives a short turn. | A provider may deliver a data message. [Firebase's receiver](https://firebase.google.com/docs/cloud-messaging/android/receive) has little time. A notification in the tray need never call the app until a tap. |

The first two rows are shared. Sound, location, transfers and push each
belong to a separate opt-in package. No unused service, permission or
push provider travels with the app. A push only hints that data has
changed. The next ordinary refresh must also find it.

## One start, with or without a view

1. The host starts the program once per process on its first thread.
   A job may arrive before the first activity or scene. Load the handlers
   and the small store then. On iOS [register each launch handler once](https://developer.apple.com/documentation/backgroundtasks/bgtaskscheduler/register(fortaskwithidentifier:using:launchhandler:))
   before the app delegate finishes launching. Do that on a normal start
   too. On Android the service uses the application context.
2. Keep the work queue separate from E24's surface and visibility state.
   With no visible scene, only the host, tasks and data services need run.
   Leave `velvet/native`'s page setup, layout, frame clock and drawing
   asleep. Do not acquire a surface, send compute work or start a picture
   to collect a result. If the user opens the app during a job, attach the
   view to the same program and read committed data. Closing the view
   releases no job twice.
3. For `finish` on a phone, record the request and **ask the system for
   a one-off fallback before starting the foreground worker**. Use a
   refresh request on iOS and a job on Android. If refused, tell the app
   that only a later launch can recover a lost attempt. If granted, keep
   the request until the result and acknowledgement are safely stored.
   Withdraw it then only if no newer revision needs it. A wake racing
   the worker checks the same claim. A wake after acknowledgement finds
   nothing left to send.

   Give the worker its input and return to the system immediately. When
   work or a timer is ready, post a turn to the first thread even with no
   display callback. Deliver completion, cancellation and expiry there,
   in order. Never wait for a worker inside a lifecycle callback.
4. Only the first terminal event for an attempt answers the host. On iOS
   install the expiration handler before starting work. Cancel promptly
   on expiry. Complete a scheduled task with `setTaskCompleted` and end
   a short extension with `endBackgroundTask`, each on its own path.
   For periodic work, submit the next refresh after the scheduled turn
   with the earliest useful date.
   On Android return true from `onStartJob` for continuing work. Call
   `jobFinished` on normal completion. If `onStopJob` wins, signal stop
   and return whether to retry instead. Ignore a late completion. Reusing
   a running job id can stop it, so combine pending requests locally and
   schedule the next due job only after the current one ends.
5. The system can terminate the process without step 4. Correctness rests
   on the durable edit and pending record. On restart discard a stale
   in-process claim, check the due time and ask again when appropriate.

### The boundary with Velt

For the library in E24 step 3a, `velt_start` must initialise tasks and
let registration finish without creating a view. `velt_run_ready` must
give ready tasks a bounded turn and return control even with work left.
The host needs the next deadline and a wake when another thread completes
something earlier. A paused renderer must not pause that wake. The first
iOS executable can use its existing application loop for these same turns.

Settle with Velt before step 3a whether start can be separated from
attaching a view, how an idle host is notified without polling, and how
pending worker results are drained or ignored at shutdown. These are
requirements for the entry points, still to be tried. The phone host
owns the system's task handles. No platform choice reaches the app.

## What goes into the package

In `app.config.velt` the app names the work once. E15's app settings
fields are still under discussion, so the spellings in both examples
may change. Field Notes declares both names in its
app record.

```ts
background: {
  send: "finish",
  refresh: "refresh",
},
```

The optional package's `app.needs.velt` declares the native support. The
following is the part for scheduled refresh. A finish-only app can use
the same refresh opportunity to resume an interrupted send.

```ts
export const needs = {
  ios: { backgroundModes: { fetch: true } },
  android: {
    services: {
      "org.velvet.background.Refresh": {
        permission: "android.permission.BIND_JOB_SERVICE",
        exported: false,
      },
    },
  },
};
```

Generate [`BGTaskSchedulerPermittedIdentifiers`](https://developer.apple.com/documentation/uikit/using-background-tasks-to-update-your-app)
from the final app id and
the names, for example `org.example.notes.dev.refresh`. Use the same
table for registration. Add `fetch` to `UIBackgroundModes` for refresh.
On Android emit one [job service](https://developer.android.com/develop/background-work/background-tasks/uidt)
protected by the system's binding
permission and a stable table of job ids. The service dispatches only
known names. Its binding permission is a restriction on callers.
It asks the user for nothing. Any actual permission the work needs
follows the app's usual sentence and consent rules.

Show the service, modes, identifiers and their origins before packing.
Reject duplicate or undeclared ids. A variant can remove a request with
`false`. With none left, omit the service and modes. A handler missing
on a cold start completes the wake as a failure and names the mismatch.

## How others do it

- [SignalX Lynx](https://github.com/signalxjs/lynx/blob/main/packages/lynx-background/README.md)
  registers named handlers early and declares iOS identifiers at build
  time. We take both. Like [Expo](https://docs.expo.dev/versions/latest/sdk/background-task/)
  we can share one worker across requests. Keep each due time separately
  so a second feature cannot change the first one's interval.
- [Flutter](https://docs.flutter.dev/packages-and-plugins/background-processes)
  distinguishes an isolate from scheduled work. We keep the same
  distinction. Its WorkManager plugin and Expo bring AndroidX. E24 uses
  the system scheduler directly.
- [React Native](https://reactnative.dev/docs/headless-js-android) starts
  named work from an Android service without a UI. Use that shape on both
  systems. [.NET MAUI](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/app-lifecycle)
  exposes window events and warns that a stopped app may never resume.
  A durable job must therefore be able to start without a window event.

## What proves it

First use the phone in a window from E24 step 1 with a clock the test
moves and a host that can refuse or expire a turn. Then use the hosts in
steps 3 and 3a. Check lock, resume and a cold wake on real devices in
step 6. Record when a request was made and when it actually ran. A forced
wake proves dispatch only. A test must never wait for a particular hour
on a phone.

| Test | Change that must make it fail |
|---|---|
| A cold refresh finishes with zero windows and zero GPU calls | Start the view with the process, or deliver work only on a frame |
| Accept the fallback, kill the process midway through a foreground send and let the scheduler alone relaunch it. The edit arrives once without a user launch. | Submit only on completion or cancel before committing the result |
| Expiry races a result, then the user opens the app | Answer twice or register the handlers again |
| Stop a job, start another and deliver the old answer | Clear the pending record by name alone |
| Kill after delivery but before acknowledgement, then open the notebook | Give the edit a new id on retry |
| Two intervals, a missed day and cancellation | Use the last interval for both, replay every missed turn or wake the cancelled one |
| Pack store, dev and a copy without jobs | Use the base id in dev or keep the service in the last copy |
