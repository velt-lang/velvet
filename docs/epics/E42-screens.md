# E42: screens: how one page follows another, and what stands around them (a plan)

**Folder:** `packages/native-router` (how a window shows the router's levels), one file of `packages/native` (following a finger), later
`packages/kit` (the bar, the tabs, a list beside its detail). **Status:** decided on 1 January 2027, as it stands here; part 1 is built, with the kit's own values (`pages` in `Adapt`); of parts 2 to 4 **the behaviour, the bar, the tabs, a list beside its page and a design by where an app runs are built** (pieces 1 to 4 in part 4: `velvet/router/tabs`, `velvet/headless/screens`, `velvet/kit/screens`, and the gallery's page "Screens"); a browser's page isn't. **Stands on:** the router in a window and its
kept pages ([E38](E38-router.md)), and the looks that adapt to where an app runs ([E9](E9-adapt.md)).

**The question:** a phone has screens that slide, a swipe that leads back, a bar with a title, tabs. Is that something the phone's target has, or
something everybody uses? **The answer:** everybody uses one and the same. A screen is a page of `velvet/router`, on every target. What a phone adds
is how it feels, and that is said once, where the app runs, never in a component.

**Done when:** the shop's window and the shelf go from a list to a book and back with the system's own movement on a phone, with none on a desk,
and not one line of either app names a system or a movement.

## The parts, in this order

1. **The movement between two pages, with the swipe that leads back.** This plan in full, below.
2. **What stands around the pages:** a bar with the title and the way back, tabs that each keep their place, a list beside its page where there is
   room. One component, whose form goes by the room.
3. **A design of your own** for all of that: the behaviour is a layer without any look, and ours is one design on it.
4. **What is new underneath, and the pieces.**

## 1. The movement

### What an app writes

Nothing. `<RouterProvider pages={all} />` is the whole of it, and a page moves as its system moves pages.

One wish a page may have, said in the table beside its title, since it is a fact about the page and not about a system:

```tsx
page(book, BookPage, { title: "A book" })                  // comes as pages come here
page(compose, ComposePage, { comes: "over" })              // something one does and puts away: it rises over the page, which stays seen behind it
page(signIn, SignInPage, { comes: "at once" })             // no movement, wherever it runs
```

`comes` is one of `"beside"` (the usual one: forward and back), `"over"`, `"at once"`. It is a type alone in `velvet/router`: a page's script and a
server read nothing of it today and pay nothing for it.

### How it feels, and who says so

The movement is a small value: the way a page comes and the way the one under it makes room.

**Without the kit** it is the window's router's own, so that "an app writes nothing" holds for every app: under a finger (`touch`) a page slides,
on a desk it doesn't move. `velvet/native/router` has these two as its defaults and chooses by what the window knows.

**With the kit** it is chosen by all that E9 knows, in E9's order: the system, then `narrow`, then `touch`. It is one more part of `Adapt`, beside
`theme` and `looks`, and replaces the router's own values:

```tsx
const MINE: Adapt = { ...ADAPT, ios: { ...ADAPT.ios, pages: SLIDE }, touch: { pages: SLIDE } };
```

**How it gets from the kit to the router:** neither may import the other. So `velvet/native` has the type and a place for it: `PageMoves` (the
value) and the injectable `usePageMoves`, a function that gives null where nobody said anything. The kit's provider provides what its `Adapt` comes to; the router
asks at each movement, as a finger or a narrower window may change it, and takes its own where it is null. An app without the kit may provide one itself, by the
same name.

| Where | `beside` | `over` |
|---|---|---|
| a phone of Apple's | the new page slides in from the far edge over the old one, which moves a third of the way and darkens a little; back is the same the other way | rises from below; the page behind it stays, a little smaller |
| a phone of Android's | the system's own: the new page fades in and moves a short way; back follows its "predictive back", where the page shrinks a little and shows what is under it | rises from below |
| a desk (no touch, wide) | none | a short fade |
| a page of a browser | none by us: what a browser offers is named under "A page for a browser" | |

The kit's `ADAPT` carries what differs from the router's own two (a slide under a finger, none on a desk): today that is Android's alone, a short way and a
fade, and not yet the page that shrinks while a finger leads back. No component and no page asks which system it is: the kit's provider is the only reader of a system's name, as in E9. The names
of the systems stand in E9's step 3; until that is built, `touch` alone chooses, and a phone of either kind slides.

**Less motion:** where the user asked the system for less, a page comes at once, and the swipe still follows the finger (that is the user's own
movement) but ends at once instead of gliding. The window knows `lessMotion` today.

### Where it happens

In a window every level of the router already stands in a view of its own, of which one is shown (`packages/native-router/src/levels.velt`). That view
is what moves. So:

- **Forward.** The new level's view has what it is at first (`enter`) and glides to its place; the one that goes under glides to where it rests
  while it is under, and is taken out of sight when it has arrived, not before. Both are styles with a spring, which the window follows without a
  render for each frame. Readers are told of the new page at once, keys go to it at once, and presses on what is still moving away do nothing.
- **Back.** The level under is shown again at its resting place and glides home; the one that goes glides out and ends when it has arrived.
- **`replace`, and a page that was made anew** (beyond `keep`, or after a link from outside): as forward, since nothing was under it.
- **A layout that stays** doesn't move. Only the outermost level that is another one does: a list of tabs or a frame with a menu stands still while
  the page in it changes.

`velvet/router`'s own code doesn't change for this: a seat gives its levels with which is under, and the window sees by comparing with what it
was given before whether one came on top, one went, or one took another's place. (`Kept` gets the page's `comes`; nothing else.)

### The swipe that leads back

The window already hears it: the event `back` with `begin`, `move`, `cancel`, `end`, how far it is (`far`) and which edge it comes from. Today only
its end is acted on. With this:

- **begin:** if the router has a page to go back to and the page that is seen doesn't say `"at once"`, the level under is shown behind the one that
  is seen, at its resting place. It is the very page one left, alive, with its state: that is what the kept pages are for. If it isn't kept (beyond
  `keep`), it is begun now, unseen, and stands behind as soon as it is ready; until then what is behind is the window's background.
- **move:** both views follow the finger, by one value that the window follows; no render, no layout.
- **cancel**, or let go before it is far enough: both glide back, the level under is taken out of sight again. Nobody was asked, nothing changed.
- **end**, far enough or fast enough: the router goes back, and the movement goes on from where the finger left it, as fast as it was. The guards
  and `beforeLeave` are asked at that moment as for any back; if one says no, it glides back as after a cancel, and the question is shown over the
  page that stays.
- **A dialog or a menu that is open** takes the swipe first, as it takes "back" today, and the page doesn't move.

### Following a finger: one piece for the router and the kit

A sheet that is pulled up, a drawer that is pulled in and a page that is swiped back are the same thing: something follows a finger along one line
and, when it is let go, goes on to one of a few places. So it is one piece, in `velvet/native` (both need it, and the kit can't stand under the
router): one file, one class for one pull. Agreed with the kit's lane:

- **It is given** begin, move, end and cancel, each with a place and a time (from a finger on an element for a sheet, from the window's `back` for a
  page), the length in points that counts as 1, which way counts, and its stops (`[0, 1]` for back; closed, half and full for a sheet).
- **It gives** how far it is (0 to 1, a little beyond with resistance), how fast (lengths a second, with its sign), and at the end one answer: the
  stop it goes to. Then it glides there by the window's spring, so a style follows it without a render for each move.
- **"Far enough" is its own**, so that a page and a drawer feel the same: through when it is half way, or faster than a threshold that way; two
  constants in one place. Less motion is its own too: it follows the finger and ends at once.

Whoever needs it first builds it; the other reads it. The router needs it for this part, so it comes with it.

### What it costs

- **When nothing moves: nothing.** No effect and no timer waits for a change, no element is there that wasn't (each level has its view already), and
  a style without a movement is the style of today. The state of a movement lives from its begin to its end. Checked before it is merged: no row of
  `packages/heapcount` and none of native's cost rows gets dearer, and going forward and back a thousand times leaves as many blocks as it found.
- **While something moves:** two views are drawn, each moved as a whole; nothing in them is laid out or rendered for the movement. Measured on a
  phone's size with a list of a thousand rows under and over: the frames of a push and of a swipe, best and median, before it counts as done.
- **A desk** has no movement, so no picture of a desktop app changes.
- **A page's script and a server** get nothing: `comes` is a type.

### Tests first

On a stage whose clock the test sets, and on `PhoneStage`:

- forward: both views are there while it lasts, each where it should be at a quarter, a half and the end; readers hear the new page alone from the
  first frame; a key goes to the new page; a press on the one that leaves does nothing; at the end the one under is out of sight;
- back by the key and back by the swipe end in the same picture;
- the swipe: begin shows the page under with its state (a counter, a field's text, where it was scrolled); half way both are where the finger is;
  cancel and a short pull glide back and ask nobody; far enough goes back, and so does a short, fast one; a guard or an unsaved page that says no
  glides back; a second swipe during the glide takes over from where it is;
- the page under was dropped beyond `keep`: it is begun at the swipe's begin, and nothing of it is seen before it is ready;
- a dialog is open: the swipe closes it, and the page hasn't moved;
- less motion: at once, and the swipe follows and ends at once;
- a desk: no frame between the two pages; `"at once"` and `"over"` on each;
- a layout that stays doesn't move; only the level in it does;
- the end of the router during a movement leaves nothing: no view, no spring, no listener;
- pictures of a half-way push and of a half-way swipe, on a phone's size.

Each with its break in `mutations.txt`, and `chance.test.velt`'s changes by chance with movements under way.

### The pieces, each a pull request that is green by itself

1. Following a finger (`velvet/native`), with its own tests and no user yet.
2. Forward and back with a movement: the router's own two, and `pageMoves` of `velvet/native` for who gives another; the tests above without the
   swipe.
3. The swipe, on the window's `back`.
4. `pages` in `Adapt` and the kit's own values, provided as `pageMoves`, when E9's step that carries it is in.
5. `comes: "over"` and `"at once"`.

## 2. What stands around the pages: a bar, tabs, a list beside its page

The app's table says which pages belong together, and one component, `<Screens>`, shows them: a bar with the title and the way back, tabs, and a list
beside its page, each in the form that fits the room. The app names no system and no form. Sketches: [all on one page](images/screens.png).

### What an app writes

```tsx
const all = pages([
  layout(ScreensLayout, [   // <Screens> as it is; who says something to it, `float` or a slot, writes that one line
    tab({ title: "Books", icon: BOOKS }, [
      list(books, BooksPage, { title: "Books" }, [
        page(book, BookPage, { title: "A book" }),
      ]),
    ]),
    tab({ title: "Loans", icon: LOANS }, [page(loans, LoansPage, { title: "Loans" })]),
    tab({ title: "Me", icon: ME }, [page(me, MePage, { title: "Me" })]),
  ]),
  page(signIn, SignInPage, { comes: "at once" }),   // outside of it: no bar, no tabs
]);
```

Each word is of use alone: without `tab` there are no tabs, without `list` no second column, and then `<Screens>` is the bar. Which tab is chosen, the
title and whether "back" leads anywhere come from the router, so no page passes them on. A page's own buttons stand where the page is written, and are
shown at the far end of its bar: `<ScreenActions><Button label="Share" …>…</Button></ScreenActions>`.

### The forms

| Room | Tabs | A list and its page |
|---|---|---|
| narrow, under 600 | along the bottom | one over the other, with the way back in the bar |
| medium, 600 to 1000 | a strip at the side | beside each other from 720 on |
| wide, from 1000 | at the side, the words beside the pictures | beside each other |

The three widths are an option, and count larger text as less room. The list has 320 points then, more with larger text, never more than two fifths of
the room nor less than 280. Turning a phone or pulling at a window changes the form and nothing else: the same pages live on, with their state and
where they were scrolled. On a desk the bar stays, a little lower. A page that comes `"over"` covers all of it.

![Narrow](images/screens-narrow.png)
![Medium](images/screens-medium.png)
![Wide](images/screens-wide.png)

### How it behaves

- **Tabs:** each keeps the pages one came by in it, so going back to a tab is going back to where one was. A press on the tab one is in leads to its
  first page. A link, also one from outside, goes to the tab that has its page.
- **Back:** first within the tab; from another tab's first page to the first tab; from there out of the app.
- **A list:** beside its page, another row takes that page's place, and back doesn't go through each of them. Alone in the room, its page comes over it
  as pages do here. Nothing chosen yet: the place beside is empty, or shows what the list gives for it (`empty`). What is opened from the page itself lies
  over it, with a way back in its bar; choosing another row ends that too, and asks first about what isn't saved. Each of the two has a bar of its own.
  What one looks for in the list may change while a page is open beside it: a `replace` from the list to itself changes the list alone.
  A link from another tab, or from outside, to one of its pages is as choosing its row: right over the list, in any room, and what lay there is over. Is something
  in that not saved, its tab comes to the front before it asks, and who stays is there. A tab without a list keeps what lies in it.
  The list knows which row is the chosen one: `besideOf(r)?.chosen` of `velvet/router/tabs`, null where the page lies over it.
- **Keys and readers:** the tabs are links, one of them the current page; a page's title is its heading.

## 3. A design of your own

No design is fixed in any of this. Some apps want tabs that float like glass, some a round button in their middle, some no words, some another frame
altogether; and the next system will look different again. So there are two layers, and three depths at which a design may be another one. At each of
them the behaviour above stays as it is, with its keys, its way back and what a reader hears.

![The same page in two designs, drawn by velvet/native](images/screens-two-designs.png)

### Two layers

| | What it is | Where |
|---|---|---|
| **The behaviour** | which tabs there are and which is open, each one's place, whether back leads somewhere, title and buttons, which form the room asks for, how much of a page is covered, how far it is scrolled, the way between two pages. No colour, no size, no element of its own | `velvet/headless/screens`, on the router's types: a module of its own, so that who has no router takes none in. It names no target, so a window, a page and a server's HTML can stand on it |
| **Our design** | `<Screens>`: the parts as the kit draws them | `velvet/kit/screens`. It is written with the slots below and with nothing that an app hasn't got |

### Three depths

**1. The looks and the theme**, for colours, sizes, edges and letters, as for all of the kit: `screenBar`, `screenTabs`, `screenTab`. They differ by
where an app runs through `adapt`, as every look does ([E9](E9-adapt.md)): `adapt={{ ...ADAPT, ios: { looks: … } }}`.

**2. A part of your own, by a slot.** What isn't given is ours.

| Slot | Draws | Is given |
|---|---|---|
| `bar` | the bar over one column: with a list beside its page it is asked for twice, and `over` says for which | `title`, `canGoBack`, `back()`, `actions`, `scrolled` |
| `tabs` | all of them, in whatever form | `tabs`, `open`, `form`, `scrolled` |
| `tab` | what is in one of ours; the press and what a reader hears stay | `title`, `icon`, `open`, `form` |
| `frame` | how bar, tabs and columns are put together | the parts as they are made, and `state`, which is told what they cover |

`scrolled` is how far the page that is seen is scrolled, and which way it went last, for a bar that shrinks. A mark that glides to the open tab is a
`transition` of the design's own, by `open`. (A spring for it was planned, `way`; it would have said nothing more.) An `icon` is a function that is told
whether its tab is open, so it may be full there and a line elsewhere.

**All of them may come through `adapt` too** (`ios: { screens: { float: true, tabs: … } }`, a `ScreensDesign`). So an app can have glass where people are used to
it and our design elsewhere, and no component asks which system it is. What a `Screens` says itself comes first; of several keys that hold the later one in
E9's order, part by part. It may change while the app runs, as with `narrow`, and the pages stay as they are.

**3. A `Screens` of your own** on `velvet/headless/screens`, when nothing of ours fits. The table of pages stays the same.

### Glass tabs, as an app would write them

```tsx
const GLASS: Style = {
  background: fade(WHITE, 0.42),
  backdropBlur: 14.0,
  backdropSaturate: 1.8,
  borderWidth: 1.0,
  borderColor: fade(WHITE, 0.85),
  shadow: { y: 8.0, blur: 24.0, color: fade(BLACK, 0.22) },
};

const GlassTabs = component<{ of: ScreenTabs }>(({ props }) => () => {
  const { tabs, open, scrolled } = props.of;
  const small = scrolled?.down ?? false;
  return (
    <view role="navigation" label="Main" style={{ height: small ? 42.0 : 58.0, radius: 29.0, direction: "row", padding: 3.0, pointerEvents: "auto", ...GLASS }}>
      <view style={{ ...MARK, translate: { x: open as f64 * 76.0 }, transition: { response: 0.35, damping: 0.8 } }} />
      {tabs.map((t) => (
        <view key={t.title} role="link" label={t.title} selected={t.open} focusable onPress={() => t.go()} style={ONE}>
          {t.icon}
          {!small && <text>{t.title}</text>}
        </view>
      ))}
    </view>
  );
});

<Screens float slots={{ tabs: (t) => <GlassTabs of={t} /> }}>…</Screens>
// For one system alone:
<ThemeProvider adapt={{ ...ADAPT, ios: { screens: { float: true, tabs: (t) => <GlassTabs of={t} /> } } }}>…</ThemeProvider>
```

### A page that goes on below what floats

With `float` the pages take all of the room, and bar and tabs lie over them. Each page is told how much of it is covered, as it is told of a phone's
camera and of the keyboard today. A page writes its content in a `<Screen>`, which scrolls, keeps free of what lies over it and says how far it is
scrolled, the same whether anything floats or not. One whose content is something else, a `List` say, asks `useScreen(c)` in its setup: `inside`
are the paddings, `scrolls` is for its `onScroll`, and `ref={box}` on what scrolls lets a reader and Tab find the page's bar in there; left out, they find it where it
stands.

How high the bar and the tabs are is measured, not said, so a design may change it at any time. One that is small while one scrolls down covers as much
as when it is large: else the page would move with it, which is a scroll up, and it would be large again.
The same while it glides back to what it was. Heights in a design go by `t.unit`, so they grow with the person's text.

What the system covers (a camera, the keyboard, the bar at the bottom) is no design's to know: `useScreen` takes the larger of the two at each edge, also
with a `frame` of the app's own. Of the system's only what isn't taken already counts: a bar or tabs that stand beside the pages lie in it themselves, and
a frame of one's own says so with `state.covers(over, taken)`. Where a design says nothing, the system's edges are what counts.

### What glass can be today

**There:** blurring, lightening and colouring what lies behind (`backdropBlur`, `backdropBrightness`, `backdropSaturate`), round shapes, a bright edge,
shadows, and all of them moved by a spring. The picture above is made with these alone.
**Letters on glass have to be read over anything.** So it has a veil of the ground's own colour: with 0.75 of it the theme's text keeps WCAG's 4.5 over
black and over white, light and dark (a test in the gallery works it out), on the open tab's mark as well; with 0.4 it doesn't.

**Who asked their system for less transparency or more contrast** ought to get a plain surface. That is another lane's work and not in this piece: the
window gives the nearest full ground in place of glass, for every design at once, and `contrast` becomes something `adapt` can ask for.

![Both designs over the same pages, in the gallery](images/screens-running.png)
![Both with tabs, narrow and wide, in the gallery](images/screens-tabs-running.png)
![The glass over each of the gallery's colours, light and dark](images/screens-tabs-colours.png)
![A list beside its page, nothing chosen and one chosen, ours and glass, light and dark](images/screens-list-running.png)
![The shelf's window on a phone, a tablet and a desk: the same lines](images/screens-shelf.png)

**Not there:** light that is bent at the edge, and shapes that flow into one another. For that an app's own shader would have to be given what lies
behind its element, which none is today. It is a piece of its own, in `velvet/scene`, and not promised here.

## 4. What is new underneath, and the pieces

- **`velvet/router/tabs`:** `tab` in the table, and a list of pages for each in the one history that back walks (`tab-history.velt`): what lay before the
  tabs, the first tab's, the open one's, and what lies over them. All tabs of an app stand in one layout, and each begins with a page without params.
- **`velvet/native/router`:** a level that is under another may stand beside it. Both live already, so nothing is made anew when the form changes.
- **A page for a browser:** `tab` and `list` are plain layouts there at first: each address works, and the browser's own history counts. What a browser
  gets of them is a module that only those pay for who write the words, as the router's script has no bytes to spare.

Each piece is green by itself, and each shows **the same table of pages in both designs**, ours and glass, in one trial app that changes between them
while it runs. What can only be done in our design is a fault of the piece.

1. **(Built.)** The behaviour and the bar: title, back, buttons, `scrolled`, `float` and what is covered; the slots `bar` and `frame`.
2. **(Built.)** Tabs: a list of pages for each in the router, the slots `tabs` and `tab`, and where they stand by the room there is. Left for later: a
   reader hears the open tab as selected, as no system's word for "the current page" is in the platform's header yet.
3. **(Built.)** A list beside its page (`list` of `velvet/router/tabs`), each under its own bar, and the widths (`widths`, `listWidth`). A page's finger
   that leads back is for one that lies over another: beside each other nothing moves. For a reader and for Tab each column is one piece, its bar and then its page, also where the bar floats and stands
   behind all of them in the tree (`readIn` of `velvet/native`).
4. **(Built.)** The slots in `adapt` (`screens`), and how pages move there (`pages`).
5. **(The shelf's window is built on it:** tabs, its list beside a book, `apps/shelf-window`, and a walk through it at the three widths.**)** To be done: a
   phone, a tablet and a desk tried by hand. The shop's window.
6. In a browser.

Measured each time: a window without it pays nothing, a change of tab makes nothing anew, and a bar that shrinks renders nothing.

## A page for a browser

None of this is built for a page now. A browser has its own way, [view transitions](https://developer.mozilla.org/en-US/docs/Web/API/View_Transition_API),
and a swipe back that is the browser's own and can't be followed. When the web target takes it: the same `comes` chooses a class on the root while
a change is shown, and the movement is CSS; the router's script gets one call around its change, and its size is counted then.

## How others do it

From their documentation, not their source.

| Who | What they do | We |
|---|---|---|
| [UIKit](https://developer.apple.com/documentation/uikit/uinavigationcontroller) | a stack of screens; a push slides in from the side, and a swipe from the edge follows the finger and can be let go either way (`interactivePopGestureRecognizer`); a sheet is another kind of coming (`modalPresentationStyle`) | take all three: the slide, the swipe that can be taken back, and `over` as a second kind |
| [SwiftUI](https://developer.apple.com/documentation/swiftui/navigationstack) | `NavigationStack` with a path of values; the movement is the system's and a view says nothing of it; [`NavigationSplitView`](https://developer.apple.com/documentation/swiftui/navigationsplitview) is columns when wide and a stack when narrow | take: an app says nothing; and part 4 is their split view, decided by room |
| [Android](https://developer.android.com/guide/navigation/custom-back/predictive-back-gesture) | the predictive back: the gesture shows what is under before it is let go, and may be cancelled; [Material's motion](https://m3.material.io/styles/motion/transitions/transition-patterns) names forward and backward, and top level changes that don't slide | take: what is under is shown while the finger is down, and a layout that stays doesn't move |
| [Flutter](https://api.flutter.dev/flutter/material/PageTransitionsTheme-class.html) | a theme holds one page transition for each system, and a test can name the system; `CupertinoPageRoute` follows the finger | take the place: in the theme's adapting, by system; otherwise: no route class for each kind, one wish in the table |
| [React Navigation](https://reactnavigation.org/docs/native-stack-navigator/) | the native stack has `animation` (`default`, `fade`, `slide_from_bottom`, `none`) and `presentation` (`card`, `modal`) for each screen, and `gestureEnabled` | take: a page's own wish is small and named by what it is for; otherwise: not a list of movements to choose from in each app |
| [.NET MAUI Shell](https://learn.microsoft.com/dotnet/maui/fundamentals/shell/navigation) | `PresentationMode` on a page: animated or not, modal or not | take: that it is the page's own fact |
| [SwiftUI, `sidebarAdaptable`](https://developer.apple.com/documentation/swiftui/tabviewstyle/sidebaradaptable) and [tab bars](https://developer.apple.com/design/human-interface-guidelines/tab-bars) | one view of tabs: at the bottom on a phone, on top or at the side on a tablet, at the side on a desk; each section keeps its place; the bar stays seen except under what is modal | take all of it; otherwise: the form goes by the room, not by the device |
| [SwiftUI, `glassEffect`](https://developer.apple.com/documentation/swiftui/view/glasseffect(_:in:)) and [`tabBarMinimizeBehavior`](https://developer.apple.com/documentation/swiftui/view/tabbarminimizebehavior(_:)) | glass as a material for any view, and tabs that shrink while one scrolls | both can be made in a slot, as far as the glass goes today; ours stays plain |
| [Flutter, `extendBody`](https://api.flutter.dev/flutter/material/Scaffold/extendBody.html) | the page goes on below the bar, and is told its height as a padding | take: `float`, and a `Screen` that keeps free of it |
| [React Navigation, bottom tabs](https://reactnavigation.org/docs/bottom-tab-navigator/) | `tabBar` draws all of it from the state; who makes it see-through adds the padding themselves; back goes to the first tab unless told otherwise | take the slot with the state, and the way back; otherwise: what is covered is told by itself |
| Android: [adaptive navigation](https://developer.android.com/develop/ui/compose/layouts/adaptive/build-adaptive-navigation), [list and detail](https://developer.android.com/develop/ui/compose/layouts/adaptive/list-detail), [principles](https://developer.android.com/guide/navigation/principles) | a bar in a compact window and a rail elsewhere; list and detail beside each other where there is room, and back by changes of the layout, not by each item; a fixed first screen, which is also the last | take all three |
| [go_router](https://pub.dev/documentation/go_router/latest/go_router/StatefulShellRoute-class.html) | a navigator for each tab, which keeps its state | otherwise: one router with several histories, so a link finds its tab by itself |
| Windows: [NavigationView](https://learn.microsoft.com/en-us/windows/apps/design/controls/navigationview), [list and details](https://learn.microsoft.com/en-us/windows/apps/design/controls/list-details) | a full pane from 1008, pictures alone from 641, a menu button below; list and details beside each other from 641 | take the three widths; otherwise: no menu button, as what is hidden isn't found |
| [The web](https://developer.mozilla.org/en-US/docs/Web/API/View_Transition_API) | view transitions between two states of a page, by CSS | later, for the web target, under the same wish |

## Decided

1. **`comes` stands in the table**, beside `title`: it belongs to a page, every target reads the same table, and it is a type alone for those that
   don't move.
2. **The movement's values:** the router has its own (a slide under a finger, none on a desk); the kit's `Adapt` (`pages`) replaces them, through
   `pageMoves` of `velvet/native`.
3. **Following a finger** is built by the router's lane with piece 1 and read by the kit's lane, which builds the drawer on it.
4. **A page under that was dropped beyond `keep`** is begun at the swipe's begin, and nothing of it is seen before it is ready.
5. **Tabs are several histories in one router**, not several providers as E38 wrote under "Later".
6. **Back from another tab's first page** leads to the first tab, and from there out of the app. **The bar stays on a desk**, a little lower. **In a wide
   window** the tabs have their words beside the pictures.
7. **No design is fixed.** The behaviour is a layer of its own, each part can be drawn by the app, and every piece is shown in two designs.
