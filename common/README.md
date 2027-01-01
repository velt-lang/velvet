# Common apps

What a target of the framework has to do, written as small apps. Every target shows the same sources and has to show the same things after the
same steps: a server's HTML, a page, the native window, a terminal. They came before the code.

| App | What it settles |
|---|---|
| `counter` | a signal, a value made from it, several writes in one handler, two presses at once |
| `rows` | a list with keys: come, move, filter, go; the row's own state and its element stay |
| `slots` | between the tags, by name, with a value; something else where one isn't given; one shown twice |
| `props` | they change, have defaults, are functions, are passed on whole |
| `model` | a value that a field changes and its parent keeps, through two components |
| `order` | in which order setup, effects, renders and computed values run |
| `inplace` | objects, arrays, a `Map` and a `Set` changed in place: who renders and who doesn't |
| `inject` | what a component gives to all in it; one store for a page |
| `late` | data that comes later, fails, is asked for again, and belongs to a key that changes |
| `typing` | a field beside data that is still on its way: what is typed meanwhile stays |
| `beforehand` | fields in late places that are filled in before a page's script is there: a select, a password, a late place in a late one |
| `faults` | errors in a setup, a render, a computed value, an effect and a handler |
| `form` | every kind of input, and what is wrong with it |
| `dialog` | a dialog above the page: open from the start, also in a server's page; what is typed into it stays; closed and opened again |
| `focus` | a ref to an element: the program puts the focus into a field, also one that has just come; an element that went isn't in its ref |
| `portal` | content whose place in the page is elsewhere: it follows the state of where it is written, and goes with it |
| `later` | a field whose value is written when it is left, or at Enter, and not at each key |
| `fields` | a form of `useForm` with a field of every kind (a text, a number, several lines, one of two, one of a list, a tick, ticks that are a list): what is typed and ticked before the script is there is the form's; every rule speaks when sending is tried; the server says what it took of each field |
| `raw` | `html={trustedHtml(…)}`: HTML that its author vouches for, as a tag's content: the same written by a server and set by a page, left alone at the takeover, and written anew only when its text is another |
| `rawlate` | the same in a place that waits for its data: what came late with a server's page is taken over as it stands, and nothing is asked again |
| `kinds` | the inputs that are neither a text nor a tick: a day, a time, a colour, a range, several of a list whose options come later |
| `begun` | a page begun before it is shown, given up, failed |
| `samekey` | a key that is worked out again and is the same: its load goes on |
| `anew` | what a change concerns is asked for anew, by its keys |
| `together` | two that want the same data at one time ask once |
| `parcel` | a load with dates, a Set, a Map, bytes and a big number in it |
| `anykey` | loads under keys that are names of every object, or have quotes in them |
| `halfway` | a page begun of which a part fails, or goes, before all its loads have answers |
| `named` | the slot between the tags, given by name too |
| `life` | an app is started, ended and started again |
| `record` | a `Record` as state is itself: names come, change and go |
| `replace` | all of an object or a `Record` at once: what the new one hasn't goes, one render |
| `shared` | a signal is a signal, whoever made it: a component, its parent or the store |
| `gone` | what a cleanup reads of a computed value whose source is gone |
| `attributes` | a spread and a style that change: what is no longer given goes, and nothing in them runs |
| `visits` | pages by their address: a layout that stays, a page that loads, a load that fails, a guard, a question before leaving, and back |
| `icon` | pictures in SVG: each element is one of SVG, also out of a component of its own |
| `inpicture` | HTML inside a picture (`foreignObject`), and a picture inside that: each element is of its own kind, fresh and taken over |
| `foreign` | text that others wrote, in every place it can stand |
| `inlate` | data that comes later inside of what came late: asked for once |
| `comments` | a component that uses itself, three deep and deeper; one comes in between two others |
| `calls` | functions on a server: a list, a change that has it asked for anew, an error meant for the caller and one that wasn't, a stranger who may not |

The apps are written in a few of HTML's tags (`main section div h1 h2 p ul li b i em u span label form input textarea select option button a`). A
page and a server take them as they are. The native window and the terminal have a small JSX runtime **of these tests** that gives them a meaning
there: that is for the tests alone, and no set of tags that is promised to anybody.

An app imports the framework as `"velvet"`. What that is, a target says in one line. Three files are the apps' own: `said.ts`, where they say what they
do, `outside.ts`, a world outside that answers when a step says so, and `lines.ts`, the functions of the apps' server, one line for each. Who
answers those is `server/answers.velt`, which only the server's program has: it answers when it has the answer, so a step of such an app is over
when its tree is shown, and says nothing of the order in between.

## Steps

`<app>.steps`, beside the app:

```
// A comment. DECISION: … is what was chosen, where the rest follows from the rules.
start
  main                               the whole tree after this step
    p#count "Count: 0"
    button#more "More"
  > render 0                         what the app said, in order
press #more
  p#count "Count: 1"                 only this element changed, nothing else on the page
  > render 1
press #same
  =                                  the same tree, and nothing said
```

| Step | |
|---|---|
| `start`, `end` | the app begins in an empty place; it ends, and `nothing` is left |
| `press #a`, `enter #a` | a press; the key Enter in a field |
| `type #a "x"` | the field's whole text is replaced |
| `leave #a` | the focus leaves the field |
| `pick #a "x"` | the option with this value; where a select takes several, that one more or, when it was chosen, one fewer; a day, a time, a colour or a place on a range by its value |
| `answer key "x"`, `refuse key "why"` | the outside answers the oldest open question |
| `mark #a`, `kept #b` | `#b` is the very element that was marked |
| `quickly press #a, type #b "x"` | all of it before anything is shown |

An element is `tag#id.class [what="is"]`, then its text on the same line when it has nothing else. Of its attributes there are, in this order,
`type` (of an input), `value`, `checked`, `disabled`, `hidden`, `href`, `title`, `style`, and then any other that shouldn't be there. Texts are
JSON; two that stand side by side are one. A block may name only what changed: an element with an id takes the place of the one that had it.

What was said begins with `>`; with `+` where only a page that stays says it (a server runs no effects); with `?` for a question to the outside,
which a page that a server began doesn't ask again; with `*` when only the last thing said counts; with
`~` for renders that only a page promises: in an app that has it, what other targets say isn't looked at; with `&` on lines side by side that
may be said in either order (a line of reason stands with them).

## Running them

`node common/page/run.mjs <script> [app …]` runs them in Chromium with the browser's own events, four ways: `fresh`, in an empty page;
`takeover`, a server wrote the page and the script makes it alive, without making one element anew; `early`, the same, but the first typing and
ticking is done before the script is there; `answered`, as `early`, and what the outside answers next comes before the script too. And a fifth
for an app with a form, `plain`: **without the script.** Its steps stand in `<app>.plain`, in the same form: the browser sends the form by itself and
the server answers with a page, which is the tree that the step names, in whatever document the browser is by then; a second `start` brings the script,
which has to take over what stands there, what was wrong with the form too, without making one element anew. What an app says isn't looked at there. A call of
a server function (`/rpc/…`) goes to the server's program as the browser sent it, in every one of them, and that forgets what it kept before each run.

## What a page costs

`scripts/budgets.sh` measures what `common/budgets.txt` allows; the programs and pages it counts are in `bench/`. For a server's pages
(`bench/pages.tsx`, and `bench/shop.tsx`, a page as an app has it) it counts instructions, the framework's beside the same page written by hand.

`bench/profile/` says where a page's instructions go, from a callgrind file of that program. The program has to be built with its functions' names,
which the one of `budgets.sh` hasn't: in `target/common/bench`, after one `scripts/budgets.sh server`,

    velt build --release -g -o b
    VELT_THREADS=1 valgrind --tool=callgrind --dump-instr=no --callgrind-out-file=cg ./b shop velvet 100

and then, with the number of pages as the divisor: `causes.py cg 100` (by what the instructions are for), `functions.py cg 100` (by function),
`inclusive.py cg 100 <part of a name>` (a function with all it calls), `callers.py cg 100 <part of a name>` (who calls it), `lines.py cg <part of a
name> 100` (line by line).
