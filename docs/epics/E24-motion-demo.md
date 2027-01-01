# E24 · A demo that moves much while a finger drags

**A plan, nothing built.** An app of ours that is good to look at and hard work for the platform: much moves while a finger drags, scrolls
and throws, and the app says itself how evenly its pictures come. It is a demo to enjoy and a measure to compare two machines or two builds
with. What is said of Velvet is from its code as it stands; what is said of others is from their documentation.

**Done when:** the app runs in a window on Linux, Mac and Windows and on a phone, by touch and by mouse, upright and wide; its own run
that plays itself gives the same three figures twice in a row on one machine within a tenth; and with "heavy work beside it" on, no more
pictures come late than with it off.

## How others do it

All three frameworks the question names have the same answer to "an animation under a finger": **what follows the finger must not wait
for the app's own code.** They differ in where that code runs.

- **React Native.** Its [animations page](https://reactnative.dev/docs/animations) sends an animation "to native before starting" so that
  "the JS thread can be blocked without affecting the animation", and names the price: only properties that need no layout, "transform and
  opacity will work, but Flexbox and position properties will not". Its [performance page](https://reactnative.dev/docs/performance) keeps
  two frame rates apart, the JavaScript thread's and the main thread's, and says a native stack is smoother as its transitions "are not
  interrupted by frame drops on the JavaScript thread". [Reanimated](https://docs.swmansion.com/react-native-reanimated/docs/fundamentals/glossary)
  adds worklets, "short-running JavaScript functions that can be run on the UI thread", and with
  [Gesture Handler](https://docs.swmansion.com/react-native-gesture-handler/docs/) a gesture
  [drives them there](https://docs.swmansion.com/react-native-reanimated/docs/fundamentals/handling-gestures).
- **Lynx.** Two runtimes, divided when the app is built: the app's code in the background, and
  [main thread script](https://lynxjs.org/react/main-thread-script.html), a small piece "privileged to run on the main thread" that
  "handles high-priority events and gestures" ([the announcement](https://lynxjs.org/blog/lynx-unlock-native-for-more.html)). Its demos
  are lists that scroll with something tied to the scroll position.
- **Flutter.** One language on the thread that builds the picture and a second thread that rasters it; its
  [performance page](https://docs.flutter.dev/perf/ui-performance) draws both as graphs with a line every 16 ms and calls a frame over
  the line jank. It shows a [card that flies into a page](https://docs.flutter.dev/ui/animations/hero-animations) and a
  [spring that starts with the finger's speed](https://docs.flutter.dev/cookbook/animation/physics-simulation).

**Taken:** movement that needs no layout (a spring in a style moves its element without a render or a layout, which Velvet has); the two
graphs and the line at the frame's length as the way to show it; a card into a page and a thrown spring as the things a demo must have;
a switch that makes the app's own thread busy, since that is exactly what their pages warn of.
**Otherwise, and why:** Velvet has no second language and no bridge. Handlers, springs and the picture are one compiled program on one
thread, so there is nothing to mark as "may run on the main thread". What must hold instead is that a handler under a finger is short,
and that long work goes to another thread (`background`). The demo is built to show whether that is enough.
**Not taken:** nobody's demo is copied, in look or in content.

## The screen

One screen, three layers, each to be grasped at any moment. Nothing waits for an animation to end.

1. **The wall.** Cards with a picture, a title and two lines, in columns that fit the width (2 upright on a phone, up to 6 wide),
   10 000 of them, thrown and caught like any list. Pictures are made by code (gradients, shapes, noise by a fixed seed): no file,
   no licence, the same on every machine.
2. **A card into a page.** A pressed card grows into the whole page, and it follows the finger on the way: dragged down it shrinks
   back towards its place in the wall, let go half way it decides by its speed. The wall under it stays alive and can be seen.
3. **The sheet.** From below, three heights, following the finger and thrown between them; frosted glass (`backdropBlur`) over the
   wall, which keeps scrolling under it from its last throw.
4. **Small things beside it.** Some two hundred: hearts that rise from a card that is pressed twice, dots that follow the finger with
   a spring each, a badge on each visible card that counts. They are the "much" of the demo and can be set to 0, 200 or 2000.
5. **The strip of figures**, always there, small (below).

Settled: a card is a picture, a title and two lines; and a second finger may hold the sheet while the first scrolls the wall, by
touch only.

## Heavy work beside it

A switch with two halves, each alone or both:
- **Another thread computes all the time** (`background`): a sum over a large array of its own, again and again. By the rule for
  work on another thread it is given numbers and makes its own data; it reads nothing of a module.
- **The app's own thread changes many rows each picture**: 500 of the wall's cards get a new number, seen or not.

The figures must not get worse with the first, and the second says honestly what the app's thread can carry.

## The measure

In the app, by a listener on the frame's parts (`meter`, what the devtools use):
- **pictures a second**, over the last second;
- **the longest picture** of the last ten seconds, in milliseconds, and which part of it was longest (app, layout, paint, hand-over);
- **late**: how many pictures of the last ten seconds took longer than the screen's own interval (60, 90 or 120 a second).

**A run that plays itself:** a list of fingers (where, when, down, move, up), the same each time, as the tests play pointers into a
`Stage`; about 40 seconds through all of the screen: throw the wall, catch it, open a card, drag it half back, throw the sheet, both
halves of the switch. At its end it shows the three figures for each part and writes them as one line of text. It plays by its own
clock against real pictures, so it measures the machine and not the list.

## What is there, and what is missing

There, read in `velvet/native`: `spring` with `set` (at once, and a later `to` goes on with the speed it had), `velocity`, `stop`;
`onDragStart`, `onDrag`, `onDragEnd` with the pointer kept; `ListView` for rows by thousands; `backdropBlur`; `background`; `meter`;
`Stage.touch` for played fingers.

Missing or not known, each to be shown by a small program before the app is built:
1. **One way of following a finger.** The router's movement between pages and the kit's drawer need the same as this demo, and both
   lanes have answered: it is one class in `velvet/native`, planned in E42 (screens, "Following a finger") and built by the router's
   lane as that epic's first piece. It stands on `spring` (set at each move, sent on with its speed at the end) and adds what three of
   us would else write three times: the length that counts as 1, its stops and which one it goes to when let go, resistance beyond the
   ends, one holder among several fingers, a grasp in mid-air, and less motion. The demo's sheet and its card stand on it and on nothing
   of their own; the demo begins when that class is up. The drawer is not built yet and will stand on it too.
2. **A card into a page.** Between a card's box and the page's: is moving and scaling a layer enough (no layout, sharp at the end),
   or does it need the size itself to move? And a picture that is sharp at both sizes. Beyond this demo the router has no element
   shared between two pages (it would have to be told which element of the page under is the one of the page over): wanted, and
   taken by the router's lane as a later piece of E42. The demo's card is one screen and doesn't wait for it.
3. **A grasp in mid-air.** A press on something that moves must find it where it is drawn now, not where layout put it.
4. **Late pictures.** `meter` tells the parts of a frame; whether it tells that a picture missed the screen's turn is to be seen.
   It needs the screen's real interval; if the window can't tell it, that is one number more in the header, for all systems at once.
5. **Played fingers in a real window.** The tests play into a `Stage`; the run needs the same into a window that is shown.
6. **Columns in `ListView`**, and pictures that are made while the wall moves without a late picture (made on another thread, shown
   when they are there).
7. **Frosted glass on a phone**: what it costs there is not known.

## Rules for the app

Only public parts, as an app of a user would be written: `velvet/native`, `velvet/kit`, `velvet/use`. No line that asks where it runs.
Pictures by code; if any file is ever added, CC0 with a `SOURCES.md`. Less motion, when the system asks for it, is honoured: the
demo then says so in its strip, since its figures mean something else.

## Order

1. The small programs for 1 to 6 above, on a window without a desktop where that is enough; a find in Velvet goes to the coordinator.
2. The wall and the strip of figures, in a window on Linux. Then the card, the sheet, the small things, the switch, the run.
3. Mac and Windows: the same run, its figures beside each other.
4. Phones, after [E24 phones](E24-phones.md) has what the app needs. The devices are the owner's: every install is asked for through
   the coordinator, with a build that has run elsewhere first.

## A comparison with others, later and only on a yes

A step of its own, not begun: nothing of theirs is downloaded or built for this plan. If it is wanted, it is fair only like this:
the same phone, charged and cool, nothing else running; release builds of all; the same screen as far as each can make it, with the same
pictures (made by the same rule) and the same number of cards and small things; the same played fingers, by a tool outside the apps
that plays them into the system, so that no app plays its own; each measured by the system's own count of late pictures, not by its
own strip; five runs each, all figures given, also where ours is behind. What each could not do the same way is written beside its
figure. The figures go to the owner first and are not put on GitHub.
