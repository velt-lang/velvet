// What goes between the C of a phone's host and the app, which is a library there: needs a coming Velt. The system owns the loop and the
// first thread; the library owns neither, and each of these gives the thread back. native/phone/library.c is the one file that calls them.
//
// All but the wake are called on one thread, the system's first, and none from within another or while a task's code is on the stack:
// host.h's calls that come within a call only queue (host.c). In this order, once in a process:
//
//   velt_on_fault       before all else, as the start may fail already
//   velt_start          the library's own code runs as an ordinary program's does, up to where it waits for the first time
//   a turn, and again   whenever `wake` was called, when what velt_run_ready said is due, and for what the system tells:
//     velvet_hear         what the system told goes to the app's windows
//     velt_run_ready      every task of this thread that is ready runs, and the app's handlers and its pictures in them
//     velvet_settle       the end of the turn
//     velt_run_ready      after velvet_settle gave 1: again, for as long as it says 0, so that the program hears of its app's end
//   velt_end            once velvet_settle has given 1, or vui_host_end came; or never, as the system ends the process without a word
//
// Nothing else goes from C into the app. There is no call for a finger, a picture or a size: each is an event in the queue that
// velvet_hear empties. Nor is there one for what the system asks and can't wait for, the text around the caret or where that is: C answers
// it from its own copy (native/common/ime.c).
#ifndef VUI_PHONE_VELT_H
#define VUI_PHONE_VELT_H

#include <stdint.h>

// --- Velt's, in every library.

// `told` gets the message of a fault that ends the process, a panic or an error that nobody caught, before it ends: on any thread,
// once. It writes it to the system's log and comes back; it calls nothing of these. The message lives until then. An exit that the
// program asks for, and a crash in C, are none.
void velt_on_fault(void (*told)(const char *message));
// 0: it runs. Else it is refused, as a second time in a process, and then nothing more is called: an end would be that of the one that
// runs. `wake(context)` asks for a turn soon: it is called on any thread, also within a turn or before this has come back, and never
// waits.
int32_t velt_start(void (*wake)(void *context), void *context);
// Runs what is ready, until nothing is. In so many milliseconds something is due next, 0: at once; -1: not before the next wake. Less: a
// mistake of ours, as another thread (-2), or a call before the start or after the end (-3).
int64_t velt_run_ready(void);
// No task runs after it, on any thread, and no wake comes. Gives what the program ends with, 0 also when it wasn't done; less: it may
// not end now.
int32_t velt_end(void);

// --- The program's: functions of velvet/platform that are exported by these names, and use its data. They wait for nothing.

// 1: an app is running (`App.run`). 0: none has begun yet, or it is over; then velvet_settle isn't called.
int32_t velvet_hear(void);
// 1: the app has ended by itself. 0: it goes on.
int32_t velvet_settle(void);

#endif
