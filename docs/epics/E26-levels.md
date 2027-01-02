# E26: levels as data files

**Status:** steps 1 to 4 are built (`packages/levels`, and Lamplight's garden in `apps/game/assets/levels`), the rest is a plan; what was tried
is told where it counts. Decided: levels are data files, code says only how things behave, and pages and small scenes stay in code
(`E23-editor.md`).

**In ten lines.**
1. A level is a text file with one thing a line: what it is, where it stands, and what is special about it.
2. Code says what a kind of thing does: a door, a tree, a crate. The file says which doors there are.
3. One changes the file in any text editor and sees it in the running game at once. An editor made for it comes later.
4. Two people can work on the same level: a small command, which git calls by itself, joins their changes thing by thing.
5. Grass and forests aren't written tree by tree: one line says how they are sown.
6. When the game is built, a tool makes a second, small form of it, cut into cells of the world.
7. The game loads the near cells and lets go of the far ones, a little in each picture, so nothing stutters.
8. What a player changed is kept in a book by the thing's name: a door stays open though its cell was gone meanwhile.
9. A mistake in a file never ends the game: it says which file, thing and value, and goes on without that one.
10. First comes Lamplight's second island, from a file, with the same picture as today.

## What was tried first

Linux, a shared machine of 2.1 GHz, release by Cranelift. 100,000 things, each with an id, a kind, a place, a turn and a seed:

| | |
|---|---|
| As text | 9.05 MB; read in 1.9 ms, parsed with its types in 54 ms |
| Five numbers for each, as bytes | 1.9 MB, copied out in 7 ms |
| A kind's own values, each checked by itself as `persist` does | 3 µs a thing with one such value |
| 100,000 places and names, made on another thread and handed over | 3.4 to 7.5 ms |
| Objects of `velvet/3d` made of them | 0.67 µs each, 224 bytes each; the first update 5 ms; taken out 0.26 µs each |
| Bodies of `physics` that stand still | 3 to 3.5 µs each, 0.5 to 0.8 µs to take out; at rest a step costs 0.002 ms, with 100,000 too |
| Lamplight's whole level today, by code | 43 ms: 171 objects, 11 machines, shapes worked out from numbers |

**So reading is not what a level costs; making its things is,** bodies above all. Making can be cut into slices and reading goes to
another thread. The shipped form is there for its size and its cells, and because it needs no check of values.

## 1. The file one edits

```json
{ "format": "velvet-level 1", "level": "garden", "parts": ["garden-ruin.level.json"], "things": [
{ "id": "c84qxe", "kind": "island", "at": [19, 1.2, -15], "land": true, "radius": 9.6, "depth": 10, "seed": 29 },
{ "id": "k3f9wt", "kind": "tree", "in": "c84qxe", "at": [-2.4, 0, 6.6], "stands": true, "size": 1.15, "seed": 31 },
{ "id": "p7aahd", "kind": "door", "in": "r2m6vs", "at": [-0.7, 0, 1.9], "opens": "k3f9wt", "note": "hides the light" }
] }
```

What E23 began with holds: JSON, as every tool knows it and it isn't the slow part; one thing a line, ids that are made once and mean
nothing, a value left at its default isn't written; an unknown kind or value is kept, and shown as a grey box in development. New, or
said more exactly:

- **The words that all things have** are `id`, `kind`, `in`, `at`, `turn` (degrees around the upright axis, or three), `scale`,
  `stands`, `land` and `note` (for people, as JSON has no comments; not shipped). A kind's own values may not have these names.
- **Lines stand as people put them:** what hangs on a thing below it, a new thing after its neighbours or at the end. `write()` never
  moves one, and to the reader the order means nothing.
- **Joined by id.** Tried with git, two people who each add 20 things and change 20 of 1,000: it asks a person in 40 of 40 joins, and in
  39 with lines sorted by id, as neighbouring lines are one place to it. So `velvet-levels join` joins by id in whatever order the lines
  stand, puts new ones behind the line they stood behind, and asks only where both changed the same value of the same thing. Git calls
  it once it is told to, a line of set-up for each checkout. Where it isn't set up, as behind the button on GitHub's page, one sees
  git's own marks, the reader says "garden.level.json:12: two versions that nobody has joined yet: velvet-levels join", and that mends
  it.
- **Ids** are six letters or digits of 32 (no `l`, `o`, `0` or `1` to mix up): two people who add 1,000 things each on their own meet
  once in a thousand times. An id is one in the level with all its parts; the reader says where doubles are. In a group any short word
  will do.
- **`in`** hangs a thing on another: its `at` counts from there, turned with it. A ring is an error of the later line.
- **`stands`** puts it on the ground below its `at`, whose height then counts from the ground. The ground is what has `land`, and how
  high it is the game says, `ground(x, z, from)`, as Lamplight does by a ray. So there are two rounds, all land and then all else, and
  no third: who must stand on something that stands is hung on it by `in`.
- **`parts`** names more files of the same form beside this one, split by hand where people work apart. A part has no parts.
- **One file and not one for each thing,** as another large engine has: there a change of which only half is committed leaves links to nothing, and a
  person can't read the folder.

**A long file is still hard to read.** What helps: notes, parts, and a command that prints a level by kind or by place, `velvet-levels
list garden --by place`. Real work on a large level needs the editor.

### Groups

A file of things that is used many times is a group, and is used as a kind is: `{ "kind": "ruin", "height": 3, … }`.

```json
{ "format": "velvet-group 1", "group": "ruin", "values": { "height": 2.5, "shut": true }, "things": [
{ "id": "d4", "kind": "door", "at": [-0.7, 0, 1.9], "open": { "not": "=shut" } },
{ "id": "w1", "kind": "wall", "at": [-1.9, 0, 0], "high": "=height", "rings": "=/d4" }
] }
```

- Its user, a level or a group, names it: `"groups": ["ruin.group.json"]`. `"group"` is what it is called: no kind of the
  game's may be, and when the file is called otherwise, that is told, and the group used all the same.
- `"=height"` takes the group's value, `not` its opposite, but not for `id` and `kind`. No arithmetic, or it becomes a language.
  `"=/d4"` is the whole id of the thing beside it (which texts are links the package can't know), `"==x"` the text `=x`.
- Its line is a thing that nobody sees, land if it says so, and what in the group has no `in` hangs on it. (On itself: told, as anywhere.)
- Nothing else inside can be changed from outside, nor by `level.put`. Whoever needs that gives the group a value more, or copies it.
- From outside a thing in it is `"r2m6vs/d4"`, for links and the book of section 5. Groups may use groups, to a depth of 8; a ring is
  told with its way, `a > b > a`. A mistake says who put it there, `ruin.group.json:3: … (put there by garden.level.json:9)`: once for
  all when the file itself is wrong, for each line when it is a kind or a place that tells. What groups bring counts as things and
  letters of the level; a line for which there is no room is empty, and told.

### Things by the ten thousand

```json
{ "id": "w4n8cb", "kind": "sow", "area": [[0, 0], [80, 0], [80, 60], [0, 60]], "of": { "plants/oak": 3, "plants/birch": 1 },
  "each": 9, "apart": 2, "size": [0.8, 1.3], "slope": 30, "map": "maps/forest", "seed": 7, "not": [[41.2, 12.0, 6.0]] }
```

- One line says where, of what, how many (one for each 9 m²), how far apart, how large (from, to), on how steep ground, and by which
  painted picture. `not` are clearings: a middle and a radius. Only `area`, `of` and `each` must be there.
- **All of it is a piece cut out of one pattern.** `seed`, `each` and `apart` say where places are on the whole plane; area, clearings,
  picture, slope and weights only say which of them count. So a corner that is moved or one clearing more moves no other tree, and
  another weight changes kinds and not places. **Another `seed` or `each` moves everything**; another `apart` those that are too near now,
  and some around them.
- How: the plane is cut into tiles of 16 places, and each throws its own by numbers that come of the seed and of where it is. Tiles have
  four colours, as a floor may, and a place keeps away from those in its own tile and in tiles of an earlier colour. So a tile hangs on
  those at most three around it, and what isn't in the area costs nothing. A grid finds who is near: the time goes with the number.
- **How near they can be:** `apart` times itself is `each` at most. With 9 m² for each, all find a place up to 2 m, 96 of 100 up to 2.24,
  82 up to 2.5, 57 up to 3. Fewer than 80 are told at the line.
- **They come to their kinds together with the lines written by hand,** in the same call of `make`, behind them. Only a kind made by
  `many` can be sown. Each stands on the ground as what `stands` does (not half over an edge, where `slope` is said), is turned by
  chance, and has the kind's defaults. A value `seed` that the kind has is one of `"sorts"`, 8 unless said otherwise and 64 at most:
  a forest grows a few forms and shows each many times, and 100,000 different trees would each be built and kept.
- The line is a thing that nobody sees. `at`, `turn`, `scale` and `in` count for the whole wood, and it may stand in a group with
  `"each": "=thick"`.
- **The picture** is the game's to read: `map: (name) => Painted | null` beside `kinds` gives width, height and one byte a pixel, 0
  none, 255 all; so the package knows nothing of PNG. The first row is at the least z. It lies over the box around the area, or over
  `"over": [x, z, x, z]`, which one wants before one moves a corner. It is asked at once, once for a line that is new. Whoever
  paints while the game runs calls `level.repaint("maps/forest")`.
- **The tool will sow when the game is built** (step 5). A painted map stays at home then, and isn't shipped. The function that does it,
  `sow(rule, ground): Sown`, is the package's and not the tool's: a game may call it while it runs, for grass around the eye or for a
  world that it makes by itself.
- **The same places to the last bit on every system,** with whole numbers for chance and only sums, products, roots and Velt's own sine.
  A test compares a sum over all places with one in the source.
- **Limits,** known before anything is sown: a line a million places and a level its 4 million things, by the box around the area;
  the tiles around it count as well, so the smallest line has 144 and some 27,000 fill a level; 256 corners and 256 clearings; no
  edge that meets another. A line that is wrong sows nothing, as a wood without its clearing would stand in the house.
- **Measured** (Linux, no graphics card, release by Cranelift, 9 m² each, 2 m apart; median in ms; the same run again differs by up to a
  third at 100,000). In the first four rows the kinds do nothing, in the last two each thing is a body of `physics`:

  | | 1,000 | 10,000 | 100,000 |
  |---|---|---|---|
  | `sow` | 1.1 | 6.4 | 44 |
  | While followed: another seed | 1.2 | 8.9 | 103 |
  | The whole wood dragged | 0.3 | 2.9 | 61 |
  | A clearing dragged, for a kind with `swap` | 0.07 | 0.36 | 3.5 |
  | A clearing dragged over bodies, all laid anew | 5.3 | 67 | 952 |
  | A clearing dragged over bodies, with `swap` | 0.08 | 0.38 | 3.7 |

  What a clearing costs is one walk over the wood, as nothing of it is worked out twice while it stays where it is. Were that too much
  one day, only the tiles around its old and new place need a look.
- Sown things have no id. A tree that must be felled and stay so for one player is named by its line and its place, rounded to a
  hundredth of a metre: `w4n8cb@41.25,12.10`. Another rule in a later version then loses that entry and hits no other tree.
- Places from a scan or another program are a file of bytes that a kind names, as it names a model.

## 2. Kinds

```ts
type DoorValues = { opens: Link; seconds: f64; look: "wood" | "iron" };
export const DOOR = kind("door", { opens: null, seconds: 1.2, look: "wood" } as DoorValues, {
  needs: (v) => [`models/door-${v.look}`],
  make: (yard: Yard, thing) => new Door(yard, thing),            // Door extends Placed
});
export const OAK = many("plants/oak", { seed: 1 as i64, size: 1.0 }, {
  make: (yard: Yard, all) => new Forest(yard, all),              // all oaks of a cell at once, as columns
});
const level = await openLevel("levels/garden", { game: yard, kinds: [DOOR, OAK, ...MORE] });
```

- **The compiler checks it:** the values' types come from the defaults, `make`, `needs` and `change` are checked against them, and kinds
  with different values stand in one list. A whole column is read in one go, at 0.11 µs a thing against 3 one by one; only where that
  fails, things are read one by one, and the value that doesn't fit falls back alone.
- **A program that wasn't built with the game,** as an editor, has its kinds as data: `plainKind("door", defaults, { make })` is a `many`
  whose names and defaults come from JSON. It reads a level as the game does, with groups, ground and what is sown. A value has to be of its
  default's sort; which two words a text may be, only the game's types know.
- **No global register** (E19, rule 2): a game hands its kinds over. `yard` is whatever the game gives its things to work with; the
  package knows places and numbers, and nothing of 3D or physics. So a game in 2D has levels, too.
- **`kind` makes one thing, `many` all of one cell in one call,** as columns: `all.count`, `all.x[i]`, `all.rotations[i]`,
  `all.values.seed[i]`, `all.ids[i]`. 50,000 trees are one forest and not 50,000 objects.
- **Places are the world's,** whatever a thing hangs on; `scale` is one number, as an uneven one would shear what hangs on it.
- **Order:** what a thing hangs on is there: made before it, let go after it, and where it can't be made, nothing that hangs on it is.
  Among things that hang equally deep, kinds come as the game lists them, and in a kind as the lines stand. What a kind is given it may
  keep: nobody changes it any more.
- **Letting go is half of a kind.** What `make` gives is a `Placed`, a class that a kind's own extends: `goOn()` makes one slice more of
  what `make` began, `release()` gives back one slice of its bodies, objects and sounds, and both say true when nothing is left. A
  `many` with 5,000 bodies gives them back over several pictures (at 0.8 µs each, 4 ms in one). A test counts bodies, objects and
  memory of the card before a cell came and after it went, for each kind of ours.
- **While one edits,** `change: (door: Door, thing) => bool` in the options takes other values or another place; without it, or when it
  gives false, the thing is made anew.
- **A `many` lets some come and go** if it says `swap: (forest, gone, come, numbers) => bool`. Each of its things has a number as
  long as it stands, at first its place in the lists of `make`. `gone` are the numbers that are free now, and the i-th of `come`
  gets `numbers[i]`, free ones first; nobody else's changes. After it `goOn` is called again until it is through. Without `swap`,
  when it is false, when more than half is other, or when three of four numbers would have nobody (they never get fewer by
  themselves), all are made anew; so they are when it throws, and that is told once. A kind that `asks` for others is still made
  anew when these are other. What can't say what it `needs` is left out, as when a level is opened; as long as it is there, each
  change that would bring it makes all anew.
- **The order of a `many` is a level's that was just made,** lines first as they stand and then what is sown. With `swap` it isn't kept
  while one edits, so nothing in the game may hang on it.
- **A kind that throws** ends with its own thing: that is told with file, line and id, left out, and let go if `make` was through.
- **`needs`** names models, images and sounds; names, not paths: where the bytes come from is the packs' concern (#314). In a level of
  cells (`plan.world`, `openShipped`) the game may say `need: (name) => Promise` and `leave: (name) => …`. Everything a cell needs is
  asked for before any of its things is made, each name once for all cells, and left once, when the last cell that needs it has gone.
  Without `need`, and in a level that is opened whole, nothing waits: `level.needs` lists the names, and each kind opens its files.
- **What is needed may come late or never.** `make` waits for it, for each thing by itself: the others of the cell appear, and what
  hangs on the thing waits with it. When the names come, it is made within the budget as anything else. A kind may say `meanwhile`,
  something plain that stands there until then, which a door that blocks the way should have; `find` doesn't give that. Land that
  waits is no ground yet: nothing comes that stands on it.
- **When it fails,** the level says so once and `meanwhile` stays. `level.ready(x, z, radius)` stays false, `level.missing(x, z, radius)`
  says that waiting doesn't help, and `level.retry()` asks again, also for cells that couldn't be read. A game that can't go on without
  a place asks these two and shows its own curtain.
- **Names of a package's kinds** begin with the package's: `plants/oak`. Two of one name in the list are an error at the start.

**Errors** name the file, the line, the id and the value: `garden.level.json:3: p7aahd: "look" is "lava": expected one of "wood", "iron":
its default counts`. They are a list, `level.wrong`, shown in development. A build ends with them.

## 3. The form one ships

One piece for each cell, and a head for the level, made from the text and its groups. **The tool is the game's own:** only the game
knows its kinds, how large they are and how high its ground is. So the package has `buildLevel(name, { game, kinds })`, and a game a
program of five lines that calls it without a window. `list`, `join` and `update` need no kinds, and are the package's program,
`velvet/3d/levels`.

- **The head**, loaded whole: format, the cells with their boxes, sizes and needs, the ids of all things that a link names, with their
  kinds, and the coarse forms (section 4). Goal: under 1 MB for 100,000 things, of which few are linked.
- **A cell's piece:** for each kind the number of things, then each value as a column: places as 4 bytes a number from the cell's
  middle, turns in 2, whole numbers as small as they go, texts once in a table. Goal: 20 bytes for a tree, 2 MB for 100,000. No names of
  values and no checks: the head has a sum over the kinds' types, and a game whose kinds are others refuses it and says which.
- **It is content in the packs of #314** and no second way of packing: a piece is a name and bytes. Until packs exist it is a folder of
  files.
- **From any thread.** A piece is read and its columns are made on another thread and handed over (above: some ms for 100,000 things).
- **No cell twice in memory.** A piece is read from its place in the file (`readAt`, or `MappedFile`, both in `velt/fs`) straight into
  its columns, and the bytes go. On a phone that place is inside the app's package, whose files Android keeps in an archive: there the
  piece must lie in it uncompressed. That is the packs' to see to; a level asks for bytes by name.
- A small game may ship the text instead, and needs no tool.
- **Built so far:** `plan.ship(game, { ground, cell })` gives two files and the mistakes, and a game's own program writes them:
  `garden.head`, loaded whole, and `garden.cells`, all cells one after the other, neighbours near each other. `openShipped(name, { kinds,
  game, read })` gives the same level as `plan.world`; `read(name, { at, length })` is the game's, `Files.read` say, and a cell is asked
  for when it is wanted, with its land. What was read and isn't wanted any more is forgotten, and read anew another time.
  - *In a cell:* for what is sown columns, places as 4 bytes a number from the cell's middle, turns about the upright one in 2. What
    stands by itself has its place, its id and its own values as JSON, for the kind to read as it reads the text. `stands`, rules, maps
    and groups are worked out: the game needs no ground for them.
  - *Told or refused:* a head that is damaged, or built for kinds with other defaults, opens no level, as nothing right could come. A
    cell that can't be read is told once in `level.wrong`, and nothing of it comes, nor of the cells over it where it is land: nothing
    stands without its ground. There `holds` and `ready` stay false, and `level.missing(x, z, radius)` says that waiting doesn't help.
    `level.retry()` reads it again, and so does coming back. Counts and lengths in the files are held against the bytes that are there before
    anything is made of them.
  - *`ship` reads back what it writes,* as a game does: a thing that couldn't be read is told with its file and line and left out.
  - *Read aside:* at most 32 cells are read at once, the nearest first, and what lies ahead as if it were an eighth of the view nearer.
    What was read is checked and made into columns on another thread, and comes to the game as columns. Nothing beyond the view is read
    before its time: at 400 m and 50 m/s a disk that takes 100 ms costs 5 m of it.
  - *Measured* (Linux, release by Cranelift, `packages/levels/bench/ship.velt`; 2 x 2 km, cells of 64 m, files that are in memory
    already): some 100,000 sown things of different sizes are 2.1 MB, 21 bytes each, with a head of 50 KB; 5,000 placed by hand are 244
    KB, 49 bytes each, from 516 KB of text, with a head of 16 KB. A head is opened in 0.4 ms (median of 20).
  - *Measured as it comes* (`packages/levels/bench/cells.velt`, the sown level, 1 and 0.5 ms a picture, a picture every 8 ms, medians of 10
    jumps; how long the game's thread was held in one go has 1.2 ms of the timer's in it, also where nothing comes):

    | | Nothing more | A read takes 20 ms | 100 ms |
    |---|---|---|---|
    | 1,000 pictures at 50 m/s: `around`, dearest | 0.8 ms | 0.7 ms | 0.7 ms |
    | In how many something within 225 of the 250 m was missing | 0 | 0 | 0 |
    | Put down, 250 m around: all is there after | 61 ms | 113 ms | 349 ms |
    | Put down, 500 m around: all is there after | 186 ms | 332 ms | 962 ms |
    | Then the thread was held for at most (median) | 1.8 ms | 3.1 ms | 3.5 ms |

  - *A full cell:* one with 10,000 lines, a hundred times the usual, holds the thread for 17 ms when it is taken over from the other one
    (median of 10). What stands once for all cells gets it in parts of 200: so its dearest picture costs 1.9 ms, where it was 53. A `many`
    without `swap` still gets all that a cell has of it in one go. Smaller cells help both.
  - *A larger world:* a level looks at all its cells every 8 m, and the head is loaded whole, and grows with the cells: 50 KB for 2 x 2 km, some 125 MB for 100 x 100 km. Then it has to
    be split: a head of heads, with a box, place, length and sum for each square of 64 x 64 cells, whose part is read as a cell is and
    kept while one is near, and only the cells of these are looked at. The form has a version for that, and `openShipped` stays as it is.

## 4. Large worlds

**Cells are the tool's, and never stand in the text:** moving a tree changes one line and no list of cells.

- A thing is in the cell where its middle is. One larger than a cell goes to a grid of cells twice as large, and so on: a mountain is in
  one of the coarsest, which is nearly always there. (Another large engine does the same and calls it loose.) A cell's box holds its things whole, and
  is what distance is measured to. A kind says how large a thing is, `size: (v) => …`; without it, 2 m.
- What hangs on another by `in`, and the things of a group, go to that one's cell. What a door *opens* does not.
- Cells of 64 m to begin with; the game may choose per level, and says how far it wants to see, `level.around(eye, 400)`. What is loaded
  is let go 20 % further out than it came, or a walk along an edge would load and drop for ever.
- **Built so far** (`LevelPlan.world`, on a level that is read from its text): `level.around(eye, 400, { make: 1.0, release: 0.5 })` once a
  picture. The budgets come with each call, so that one day one can be shared with whatever else loads. One cell is made at a time, the
  nearest first, slice by slice; a thing is found once it is whole, and from the moment its cell begins to go no more.
- **Land first:** all land that a cell meets is there before it and goes after it. For what moves, `level.holds(x, z)` says whether the
  ground that belongs under a place is there. Where it isn't the game makes a body `fixed` until it is, and then `dynamic` again: it
  waits instead of falling. `level.ready(x, z, radius)` says whether all is there: before a jump ends, or a curtain goes up.
- **A `many` with `swap` stands once for all cells.** So a forest grows its few forms once, and numbers that are free are used again:
  there are never more than things stood at once. Nothing is lost by it in drawing, as `velvet/3d` looks at each object's sphere by itself,
  whatever its number: of 100,000 the same 14,405 are seen, in one call and 0.5 ms, with numbers mixed or cell by cell. A kind that
  melts many into one shape has no `swap`, and stands once for each cell.
- **When a kind throws or refuses:** what it has in common for all cells is let go and made anew in one picture, with the new ones,
  and without them when that fails too. So one bad thing takes along only those of its kind that come with it in its cell. A game
  asks `find` anew each time, and keeps nothing of it. What others hang on never goes into what is common: it is made for its cell,
  or they would lose it then.
- **Not yet:** a kind that `asks` for what is around it, as Lamplight's grass does for the ruin, is refused in a level of cells. It
  would have to wait for its neighbours' cells, and be made anew when these are other: a step of its own after the shipped form.
  That a wood finds no ground anywhere is told only when a level is opened whole.
- **Measured** (Linux, no graphics card, release by Cranelift; 100,000 stones over 4 x 4 km, a body each, on 2,500 pieces of ground,
  400 m seen, a minute at 50 m/s): the dearest of 3,600 pictures cost 1.5 to 1.9 ms, 99 % at most 1.1, half of them nothing. A jump
  right across the world: all is there after 28 to 43 pictures, none dearer than 1.9 ms. Standing still: nothing. `holds` is asked
  for each moving body in each step: 0.08 µs.
- **How far out places are exact:** `physics` counts with 64 bits, a card with 32. There two places beside each other are 0.24 mm apart at
  4 km from the middle, 1 mm at 16 km and 8 mm at 131 km. Up to some 16 km nobody sees it. A larger world has to move its middle along
  with the eye; nothing here stands in the way of that, as only the game knows what the card is given.
- **`stands`, across cells:** the tool works the height out, so a shipped cell needs no ground from its neighbour.
- **A link** is an id. A kind says which of its values are links, `links: ["opens"]`, a text or a list of them: one that names nothing
  is told when the level is read. `level.find(link)` gives the `Placed`, or null while its cell isn't there, and the type says so. A link never
  loads a cell: in another large engine things that refer to each other are put together, and one far reference moves a whole group to a coarse grid.
  Who must act far away writes into the book: `level.book.set(link, "open", true)`, and the door is open when it comes.
- **What goes on in a cell that is away: nothing.** A kind that needs it is told how long it was away and catches up by calculation:
  `away` in `Thing`, seconds of the game's time. A train through the whole world is the game's, not a cell's.
- **Far cells** are seen in a coarse form, made by the tool from what kinds give it (`coarse: (v, clay) => …`). The head has its place
  from the start.

**What one picture may cost:** 1 ms for making and 0.5 ms for giving back, of 16.6; the game may give other numbers. A slice is one
thing of a `kind`, and a `many` says itself how far it got. That is about 300 bodies or 1,500 objects a picture. Within 400 m there are
some 120 cells of 64 m; in the world of the goals below 3,000 things stand in them, a body each: 10 ms of work, so 10 pictures, or at
the start all at once behind a curtain. Cells come nearest first, and those ahead of the way one goes before those behind.

**Goals for 100,000 things in 4 × 4 km, and what came of them** (Linux, no graphics card, release by Cranelift, on a machine that others share;
`apps/game/bench/world.velt`: 95,000 stones sown and 5,000 by hand, a body of `physics` each, on 2,500 pieces of ground, shipped and read from
the disk, whose files the system has in memory; a quiet Mac is still to come). Two of them are missed:

| | Goal | Measured |
|---|---|---|
| On the disk, without models | 3 MB | 2.7 MB, of which the head 0.26 |
| Head in memory, always | 2 MB | 1.9 MB on the heap for 5,600 cells; the program grew by 5 MB |
| Things in the cells within 400 m, 3 % of the world | under 5 MB with bodies, without models and images | **missed:** 4,046 things take 1.5 MB in levels, and their bodies 13.9 MB in `physics`, 3.5 KB each, on the heap (`apps/game/bench/world-memory.velt`); the program grew by 18 MB |
| From the start to all within 400 m | 0.5 s, without models and images | 0.07 s the first time, a picture's work at a time; 0.04 s again in a warm program. The files were in the system's memory each time |
| Flying through at 50 m/s | no picture more than 2 ms dearer than standing still | **missed:** the dearest of 216,000 pictures cost 2.1, 2.6, 4.3 and 5.4 ms in four runs, on a machine that others share; half of them cost nothing, 99 % at most 1.1 ms. That is `around`. What was read is taken over between two pictures, on the same thread: with that, and with the wait for the timer that gives it the turn, 99 % are at most 2.1 ms and the dearest is 5.8. Nothing within 360 m was ever missing |
| In a picture in which no cell comes or goes | no memory made, under 0.05 ms | none (`packages/heapcount/tests/levels.test.velt`), 0.001 ms |
| Memory over an hour of flight, 180 km | | 43 MB after ten minutes, 45 after fifty, for the whole program |

- **The bodies are the largest part** of a world that is near: whoever wants less memory begins in `physics`, or gives far things no body.
- **What a cell has comes with somebody near and goes with them,** tables and all: of 2,000 doors that were seen nothing stays but some
  tables as large as they once had to be.

## 5. What stays: the book, and saved games

- **The book** is a table by id for the whole world, apart from its things. A kind writes into it by `keep` when a cell goes and before a
  game is saved, and the thing finds it in `thing.values` when it is made again. The game writes by `level.book.set(link, "open", true)`,
  wherever the thing is, also far away.
- **Only what differs from the level is in it:** all else comes from the level again, so a better level reaches old games.
- **A saved game is the book as a file,** with what the game's own code has to keep in it as well, `book.own`, any JSON: so both are always
  of one moment.

  ```ts
  book.own = JSON.parseValue(`{ "seconds": ${game.seconds} }`);
  level.keep();                            // or level.saving(0.5) in each picture until it is true
  await saveBook("saves/first.book", level.book);

  const { book, fresh, older, trouble } = await readBook("saves/first.book", { kinds });
  ```

  - **Whatever stops a save, one whole book is there.** The new one is written beside the file and flushed to the disk; then the last one
    becomes `<path>.old`, and the new one takes its name. In between only the older one is there: `readBook` takes it, and tells no
    fault. A test stops a save after each of its steps.
  - **A file that can't be read** never becomes `.old`, or the good one would be gone with the next save. It is put aside as `<path>.broken`:
    it may be a newer program's. (Only the last such one is kept.) `readBook` takes the older one and says it in `trouble`, for the player.
  - **A file that another program holds for a moment,** as those that look at each new file do on Windows, is tried again for half a second. When it
    is held on, a save throws and nothing was moved, or what was moved has its name back. `readBook` then gives no book, though there is
    an older one: the newest is still there, and whoever went on from the older one would lose it. The player is asked to try again. So it is
    with all else that says nothing of what is in the file, such as too many open files; only a text that is no book, or a disk that can't
    read it any more, lets the older one count.
  - What was made is read back before it takes the place of a good one.
  - `readBook` doesn't throw for what a disk can do. No file at all is a new game (`fresh`); one that is there and can't be read, without an
    older one, gives no book, so a game doesn't begin anew over it without a word. What of a book that was read doesn't count is in
    `book.wrong`.
  - `saveBook` throws what the system says, such as that there is no room, also when that shows only by a part that was written, and the
    file is as it was. It throws for a book that is larger than its own limits, before anything is written. Of two at once the later one
    counts, however the path is written. Two programs at once are too many for one file.
  - The book is as it is at the call. Its text is made there and then, on the thread that draws, and all else on another one. Measured (Linux, release by
    Cranelift, a shared machine, medians of 20): 5 ms for 5,000 things, 120 for 100,000; saved after 10 and 170 ms; read in 9 and 210.

- **Built so far** (`plan.world` and `openShipped`; a level that is opened whole has no book, and a small game that wants one takes
  `world` and looks infinitely far):

  ```ts
  const kinds = [door, tree, …];           // all of the game: what is in a book is theirs, and of their versions
  const book = saved == null ? new Book({ kinds }) : Book.from(saved, { kinds });
  const level = plan.world(game, { ground, book, clock: () => game.seconds });
  level.book.set(door, "open", true);     // near or far
  level.book.remove(tree);                // for good, and what hangs on it
  level.keep();                           // what stands here now has become
  await saveBook(path, level.book);
  ```

  - A kind says `keep: (placed, values) => values`, for `many` with the number before `values`. It is asked when a cell goes, when what
    stands once for all cells is made anew, and by `level.keep()`. `ages: true` and `whole` are said beside it.
  - What the game writes of a thing that is there reaches it in the next pictures, one thing in a slice of the budget: by the kind's `change`, or it is made anew with what
    hangs on it, and with those it was made together with. All of these keep what has become of them. What the game writes counts over
    what the thing itself would keep.
  - `restore(link)`: as the level says, whatever has become of the thing. `remove` and `restore` are the two that forget.
  - `remove` notes the time in `left`, so that a bush can bear again: the game looks at `book.left(bush)` and restores it. What is sown on
    a thing goes and comes with it. When it is the line itself that sows, each cell follows when it comes the next time.
  - `level.keep()` goes through all that stands there in one picture: 60 ms for 5,000 things whose kinds have `keep`, 210 for 20,000. For a
    game that saves by itself there is `level.saving(0.5)`, called in each picture until it says true: half a millisecond each time, 5,000
    things in 120 pictures, none held up for more than 0.9 ms. Each thing is in the book as it was in one of these pictures. Then the
    book's text is made in one go, 9 ms for 5,000 entries (`packages/levels/bench/keep.velt`, Linux, release by Cranelift, a shared machine).
  - A kind that stands once for all cells isn't asked while it takes some more or lets some go: `saving` takes others first, and makes it whole
    when for thirty pictures nothing else was left; `keep` does it at once. It ends however one goes: 6,100 things, half of them stones that
    are whole only after three slices, take 150 pictures while one stands, 160 at 5 m/s and 300 at 30 m/s.
  - What belongs together may be torn apart over pictures: a sword that goes from one chest into another is in both, or in none. A game that
    moves it writes both by hand in the same moment, `book.set(chest, "has", …)`, which counts over what a thing says of itself; or it
    calls `keep`.
  - Land that is there stays as it is until its cell comes again: others stand on it, in many cells.
  - **A thing can be carried somewhere else**, with all that hangs on it:

    ```ts
    level.move(chest, { at: hand, turn: 30 });                        // put down there; or a whole rotation
    level.move(cup, { at: { x: 0.0, y: 0.8, z: 0.0 }, in: table });   // hung on something
    level.move(key, null);                                            // in a bag: it stands nowhere, and is saved
    level.book.restore(chest);                                        // where the level has it
    ```

    - It keeps its name and all that it has. It goes in the next pictures: as it stands, without a gap, where its kind and those of all that
      hangs on it take a new place by `change`; else they go and come again. So a kind whose `change` can't take a place says false for one.
    - A `turn` or `scale` that isn't said is what it was, the same number by what it hangs on then. With `stands` the height counts from the ground there; a shipped level needs the game's
      `ground` for that, as its own things have their heights in the file.
    - **False, and told why,** for land, for what is sown or has something sown on it, for what is gone, for a place that is none, for what
      would hang on itself or as the 65th in a row, on land that stands once for all cells (a `many` with `swap`), and where the book has no room for it. Of a shipped level only what is near is known: what lies far away can be carried when it was carried before.
    - What hangs on a thing that is removed stands nowhere, keeps its entry, and is there again when that thing is given back.
    - Each that hangs on nothing that was carried is a cell of its own, with all that hangs on it, so it comes and goes as the level's cells
      do. What hangs on a thing of the level comes after that one's cell and goes before it.
    - A better level reaches it: its new values count for what was carried too, but not over what was changed since. In a shipped level that is so
      from when somebody was where the level has the thing. What the level hung on it since comes along. Where the
      level has another kind of thing by that name, that one stands, in a shipped level likewise from then on. A thing that the level has no more stays where it was carried, and that is told.
    - **Measured** (`packages/levels/bench/carried.velt`, Linux, release by Cranelift, a shared machine; medians): 95,000 trees and 10,000 crates with a lid on 4 x 4 km,
      400 m seen. With 1,000 carried the level is open after 71 ms, 57 without any, and all is there 8.8 ms later instead of 8.5; with 10,000 after 252 ms
      and 40. To carry one: 0.1 to 0.3 ms until it is there with its lid, 1.3 to 2.3 while 10,000 are elsewhere. The first one in a level from its text
      costs 4 ms more: then a table is made of where all things are.
  - **Not yet:** `added`, and a kind's own word that it moves about; the book's text in parts, a picture at a time (each entry could keep its text until it is other).

### The book's form

Games are saved with it, so these words stay what they are:

```json
{ "book": 1,
  "kinds": { "door": 2 },
  "things": {
    "p7aahd": { "of": "door", "set": { "open": true } },
    "ruin/k3": { "of": "bush", "gone": true, "left": 812.5 },
    "h2c9de": { "of": "crate", "at": [12.5, 0, 3], "turn": 90, "in": null, "stands": true },
    "w4n8cb@1240,-715": { "of": "plants/oak", "gone": true }
  },
  "added": {
    "=k7": { "kind": "crate", "at": [4, 0, 2], "stands": true, "set": { "full": true } }
  }
}
```

| Word | What it says |
|---|---|
| `book` | The version. A program reads its own and all older ones, and refuses a newer one with a plain sentence. It goes up only when a program that doesn't know a new word would do something wrong; a word that can be left alone doesn't raise it |
| `level` | Which level it is of, as its file is called without folder and ending. When a level of another name is opened with it, that is told, and the word becomes that one's |
| `kinds` | The version of each kind's values when they were written, where it isn't 1: for the steps of section 6. All entries go through these when the book is read, so one number for each kind is enough; a kind that the program doesn't know keeps its number and its entries |
| `past` | In the head: older tables of `kinds`, a list. In an entry: which of them held when its values were written. A program that reads a book with older numbers gives this word to each entry whose kind can't be known yet, one without `of` or with `since`, and to one whose step failed. When the thing is met, or the book is read again, its values go through the steps from that number, and the word goes, as does a table that no entry names. (An entry that names a table which isn't there is put aside to the letter; while there is one the tables keep their places, and `null` stands where one is left free for it.) While an entry has the word nothing of its values counts, and none is written |
| `things` | What is other about things that the level has, or that its lines sow, by their ids and in the order of these |
| `of` | The kind the thing had. When the line is of another kind by now, the entry counts for nothing, and what the game writes begins a new one |
| `since` | What the game wrote while nobody could say of which kind the thing is by now, as its cell of a shipped level hadn't been read: the names of the values, `["open"]`, or `"all"` when it was removed. It counts for whatever kind stands there when somebody meets the thing, however often the level changed. Then the word goes, and `of` is the kind that is there |
| `set` | Its values that differ, whole and never merged: a list or an object is written as one. A `null` is a value. In a place of their own, so no word of the book can ever be one of a kind's values |
| `gone` | `true`: it is there no more, nor what hangs on it |
| `left` | When somebody was last near it, by the game's clock in seconds: for kinds that say `ages: true` |
| `at`, `turn`, `scale`, `in`, `stands` | As in a line: it is somewhere else now, and hangs on what `in` says, or on nothing. `"at": null`: it is in no place, but in a bag. The others count only beside `at`. `turn` may be a rotation's four numbers. What hung on the thing has such words of its own: it came along |
| `own` | In an entry with `at`: what the level said of the thing's values, so that it can come where its line isn't at hand. The line counts over it as soon as somebody meets it, and `set` over both |
| `added` | Things that the level doesn't have, put there by the player: the words of a line, and its values in `set` as above. Their ids begin with `=`, which no file can say, so no later level has the same. **Kept, and not used yet** |
| `own`, in the head | What the game itself keeps, any JSON: `book.own` |

- **An entry of another version of its kind** isn't mixed with what this program writes: `set` writes nothing of it, and `book.wrong` tells
  that; nor does `keep`, which `level.wrong` tells once for each kind when the level is opened. (An older one goes through the kind's
  steps first.) While a book has any such kind, nothing is `set` of a thing whose kind nobody knows yet. So the head
  of a shipped level says the kind of each thing that a link names, or a newer version of one kind would stop all switches from afar. `gone` is no
  value and holds for every version: `remove` writes it beside the values that are there, and `restore` takes only it back.
- **A game can't write what it can't read:** a value with NaN or without end, one that is too long, and one thing more than a book may
  have are refused where they are written. Entries that can't be read count among them.
- **Numbers:** a whole number is exact up to 2^53. A larger one, such as somebody else's id, is written as a text.
- **What a program doesn't know** in the head, in an entry or in `added` it keeps and writes again.
- **Sown things** have no id. They are called by their line and place, in whole centimetres and as the line sees them, so a wood that is
  moved as a whole keeps its felled trees. `line@x,z`; the second of one name ends with `,2`. A name means one of all places that were
  sown, whether something stands there or not: those that are called so, then the nearest within 2 cm, as a shipped level has its places in
  32 bits. A wood that is painted or sown otherwise forgets them where its places are
  others.
  - A kind of many gets the name by `all.link(i)`, `level.find` takes it, and `level.book.remove(all.link(i))` fells the tree: it goes in the next
    pictures, or doesn't come where its cell isn't there yet. `restore` lets it grow again.
  - Where the line sows another kind there by now, that one was never felled, and stands.
  - The head of a shipped level says from where each line sows, 64 bytes for a wood, as only that makes a place a name.
  - Of a sown thing only `gone` counts. It has no line that could have other values: what the game `set`s of one is kept, and not used.
  - While somebody moves a wood in the text, the old tree and the new one of its name may both stand for some pictures.
  - **Measured** (`packages/levels/bench/felled.velt`, Linux, release by Cranelift, a shared machine): 95,000 trees on 4 x 4 km, 400 m seen: all is there after
    3.3 ms with none felled, 4.9 with 1,000, 9 with 10,000 and 25 with 50,000. To fell one: 0.1 ms.
- **Values that belong together:** a kind names them, `whole: [["wide", "high"]]`, and when one of them differs all are written; when the
  game has written one of them from afar, the others come beside it as soon as the thing is met. A step from an old version to a new one
  gets what is there: a value that is missing is the level's own.
- **A value that no longer fits** falls back alone to the level's own, and that is told. It stays in the book until another is written: a
  later level may take it again.
- **One level at a time** has a book: a second one that is opened with it is refused. It is free again when the first is let go.
- **Who may change an entry:** `set`, `remove` and `restore`, `level.move`, and `keep` of a thing that stands there whole. A cell that is half made, a
  thing that waits for what it needs, what stands there meanwhile, a cell that couldn't be read: their entries stay to the letter.
- **What `keep` gives** is compared as the line's value is read, so nothing counts as changed that isn't. A number without end can't be
  written: that is told, and the old value stays.
- **A damaged book, or a stranger's:** a place that is none counts as if it weren't there, so the thing is where the level says; things that hang on each other in a
  ring, on what nobody knows, or more than 64 in a row, stand nowhere. No more than 100,000 cells come of what was carried (`BookLimits.carried`):
  what is beyond that comes when there is room.
- **`own` in a book of a newer program** isn't used and stays as it is; the thing has what the level says, and comes with the kind's defaults where no line is at hand.
- **Growth:** `left` alone is kept for 100,000 things, those seen last. The others are as if nobody had ever been there: a bush that
  forgets is better than a game that can't be saved.
- **The clock** is the game's and goes on over saves. One that has gone backwards gives 0, no negative time, and one that says no number says 0.

## 6. Change with time

- **`"velvet-level 1"`** is the text's format. A reader takes its own number and all below it; a higher one is refused with a plain
  sentence.
- **A kind has a number of its own** when its values were renamed or mean something else, and a step from each number to the next:

  ```ts
  kind("door", { state: "shut", knocks: 0.0 }, {
    version: 3,
    from: {
      1: (old) => renamed(old, "hits", "knocks"),
      2: (old) => stateOf(old),              // { "open": true } becomes { "state": "open" }
    },
    links: ["opens"],
    …
  ```

  - The head of each file, of a level, a part or a group, says which numbers its lines were written with: `"kinds": { "door": 2 }`.
    Without the word it is 1. So whoever writes a new file by hand for a kind of version 3 says so in it.
  - A step gets the values that a line or a book says, as JSON, and nothing else: no `at`, no `id`. What isn't there is missing, and a
    step shouldn't put it there: a book has only what differs from the level, and a value that a step adds would count over the level's.
  - What it gives is looked at as what a line says. When it throws, gives no object, or gives a word that all things have, that line is
    left out and told. In a book the entry stays as it is (`past`, section 5).
  - Lines of a newer number than the program's are left out, those of that kind alone, and it is told once for each file.
  - A step that is missing is told when the kinds are given, not when somebody comes with an old saved game. So the steps stay for good.
  - `updateLevel(name, { kinds })` gives the text of each file as it would be written today, all else in it to the letter: for a program
    of the game's own that writes them, as only that knows the steps. (`velvet-levels`, the tool, doesn't.) Where a line of a group has a
    value of the group, `"=height"`, no step can know what it is: that is told, and the kind keeps its number in that file.
  - Saved games go through the same steps, once: when `Book.from` reads them. What is saved then has the new numbers. So a book is given the
    kinds when it is made, all of the game, and nothing is ever written in it without a version; a level takes only a book that has the
    same ones.
  - A program that is older than a book leaves alone what it can't read, and says so: a save of version 3 that version 2 opens and saves
    again is the same text for version 3.
- **The shipped form has no past:** it is made anew by each build, and never read by another version of the game. Its head has the version
  of each kind, and a game with another one refuses it in words.

## 7. While it is being made

**A saved file is seen within 0.15 s, whatever the size of the level, and nothing is built for it.** It works with any text editor (step
3). In the editor to come, where nothing has to be noticed, a dragged value is in the next picture.

- `followLevel` in place of `openLevel`, and `level.step()` in each picture. Another thread asks the files' times twenty times a second
  (Velt has nothing that tells). Lines with the same letters aren't parsed, and all that isn't other is the same object still.
- A thing with other values gets `change`, else it is let go and made again, with what hangs on it. When land changes, what stands on it
  is put down again. So **the game's ground counts land alone** (`Thing.land`), or a gate that is moved climbs upon its own beam.
- **Measured** (Linux, no graphics card): in Lamplight 114 ms from the save to the picture, 126 at 95 %, 40 of them for drawing. One value
  while somebody drags it: 0.13 ms among 10,000 things, 3 to 4 ms in Lamplight, 8 for its whole island. A new text of 10,000 lines in
  which only the inside of one is other: 0.7 ms, as only that one is read; any other: 26. A group that 2,500 lines
  use: one dragged 6 ms, with another value 14; another place in the group itself, so in all: 69.
- **Held by a test:** after each of 1,000 changes by chance the same world and mistakes as a level made anew. From step 5
  on what a player did stays, by the book, unless the file changes just that value.
- **A level of cells is followed as well:** `followPlan(…)` and its `world(game, { ground, cell })`, `level.step()` in each picture. Cell by
  cell the newest text is held against what is there: one in which nothing is other stays as it is, object by object; one with
  anything other goes and comes anew within the budget, and with it what stands on land that is other. A clearing or a moved tree is one
  cell or two, another seed is all of them. What has become of things stays by `keep`. There is no `put` for it yet: a thing that is
  dragged is dragged in a level that is opened whole. Held by a test: 240 changes by chance to four levels while somebody walks and half
  of the work is under way, each time the same as a level made anew.
  Among 100,000 things and 5,000 lines on 4 x 4 km another line, or a clearing, is there 80 ms after the text is told, and one picture; another
  seed after 24 pictures (`packages/levels/bench/live.velt`, medians of 20). Those 80 ms are one go: `step()` holds its picture for so long.
- A file that can't be read (saved half) changes nothing, and `level.trouble` says why. A changed kind is code, and `velt dev`'s (E23).
- **For the editor** (E23, step 5): while one drags, `level.put(id, json)` with all that the line says, in each picture; on letting go
  `LevelFile.set` and `write`, which leave all else to the letter, and the file is saved. Beside a text: `level.change(file, text)` at
  each letter. The next `level.step()` tells the game. Still to come: `level.pick(object)`, which gives the id.

## 8. Not locked in

- **Phones:** cells and slices are numbers that a game sets per device; `level.shrink()` lets the farthest go when the system is short
  of memory (E24). A cell whose pack comes later waits, as with any `needs`.
- **A level from somebody else** is data and has no code in it. The reader holds limits as the glTF reader does: bytes, things (4
  million), depth of groups and what they unfold to, length of a text; numbers must be numbers, names no paths. The shipped form is
  checked in the same way, each count against the bytes there are. A kind must be safe for any value of its type: that is the game's to
  see to, and the documentation says so.
- **Left out on purpose:** code or conditions in a level, changing inner values of a group from outside, two people in one level live,
  several players (they would need ids, one book on the server and the same places everywhere).

## 9. What others do

| | What they do | What of it went wrong, and what we take from it |
|---|---|---|
| Unity: scenes, prefabs | One text file a scene, YAML, with numbers as links; prefabs in prefabs, any inner value can be changed from outside | Its merge tool doesn't get all ([manual](https://docs.unity.com/en-us/engine/current/manual/get-started/project-configuration/version-control/smart-merge)), and Unity's own advice speaks of overrides that land in the wrong place, of conflicts, and of locking files ([blog](https://unity.com/blog/author-scenes-and-prefabs-with-verson-control)). Hence flat lines with ids, joined by a simple rule, and groups with a list of values |
| Unity: Addressables | Content by name, in bundles that are counted | A part of a bundle can't be let go: all of it stays until its last piece is released ([manual](https://docs.unity.com/en-us/com.unity.addressables/4.1.2/manual/memory-assetbundles)). Hence each piece by itself, by name |
| Another large engine: a world divided by itself | Cells made by the engine from one world, by size and middle | Things that refer to each other are put together, and a far reference moves the group to a coarse level. Hence links that load nothing |
| The same one: a file for each thing | Only in the editor; cooked into the level | Submitting only some of the files leaves references to nothing. Hence one file, split by hand |
| Godot: `.tscn` | Text; a node was found by its name and place in the tree | Ids of nodes were added in 4.6 so that moving and renaming don't lose them ([upgrading](https://docs.godotengine.org/en/latest/tutorials/migrating/upgrading_to_godot_4.6.html)). Hence ids from the first day |

## 10. The steps

The package is `packages/levels`, `velvet/3d/levels`, on `velvet/math` (and later `velvet/threads`) alone; the tool is a program in it. Each
step is a pull request.

| Step | What | To see or measure | Tests that hold it | What can't be changed any more after it |
|---|---|---|---|---|
| **1. Reader and kinds** | The text, parts, `in`, `kind` and `many`, `Placed`, errors, `write()`, `list`, `join` | `list` prints a level; 10,000 things read and made: 63 ms | Read, written and read again: the same letters. 10,000 random files and as many broken ones, a fixed seed: never an end, never more than the limits. Each error names its place. 1,000 joins by chance: no change lost, asked only for the same value | the words of a line, ids, `kind` and `many` |
| **2. Lamplight's second island** | `stands`, `land`; the island, its trees, ruin, door, crate, gate, beacon and lights as lines; the bridge and the raft stay code | The island from its file, played; the lines beside today's code | The same goldens to the last pixel, the pilot's run to the end in the same time | |
| **3. Live** | Watching, comparing by id, `change`, the message over the picture | A tree moved in a text editor beside the running game; from the save to the picture: best and median | 1,000 random changes: the same world as one made anew from the file. Broken halves change nothing | |
| **4. Groups and sowing** | Group files, `sow`, painted maps | The ruin as a group, three of them; a forest from one line | 500 random changes of a level and its groups, as in step 3. The same places on three systems, by a sum | how a sown thing is named |
| **5. The shipped form and cells** | The tool, columns, `around`, slices, the book, links across cells | The table of section 4, flying through 4 × 4 km | Text and shipped form give the same things. Walks by chance: no thing twice, none missing, nothing left on the card or in the physics | that cells aren't in the text |
| **6. Saved games** | The book as a file, `version` and `from` | A door that is still open after a new start and with a newer level | Old files kept as test data, one for each version | the book's form |
| **7. Far cells** | Coarse forms | A view over the world, triangles and ms | Goldens near the border | |

- **Step 2 was the proof.** The garden is fourteen lines and their kinds. The pilot is through in the same 89.43 s, and six of nine
  pictures are the same to the last pixel. In three, 145 to 290 of 144,000 pixels differ, and the page's golden is new, for two causes,
  each tried by itself: the crate lies half a degree otherwise on an island that is three meshes now, a line each, and was one (it comes
  to rest there; on the one it still crept after a minute); and places in the file are rounded to 0.1 mm. Without both the old goldens
  pass. Bridge, raft and crumbs stay code until both sides of them are lines.
- **Read once, made often:** `readLevel` gives a plan whose `open(game, { ground })` makes the level at once; `openLevel` is both in one.
  The plan knows how many things of a kind it has, also those that are sown, before the first is made: `world.reserve(plan.count("stone"))`
  makes the physics' room at once. With that, and eight shapes for all stones in place of one each, 4,395 stones take 2,055 bytes each, not
  3,314, and are laid in 12.9 ms, not 34.9 (Linux, release by Cranelift, medians). A world of cells has no such number: the game says one.
- **What waits for others:** step 5 begins with a folder of files and takes packs when #314 has them. Forests of `velvet/3d/plants` are the
  first `many` of a package. One can stop after 3, for games of Lamplight's size.
- **A game without levels pays nothing:** it doesn't import the package. A test looks for its name in `hello`, as E20's does.

## 11. Worlds that are made while one walks (step a is built, the rest is a plan)

**Goal:** the next part of a world comes from a file, or a function of the game makes it up from a seed, and nobody in the game can tell which.
First shown by a city without an end, another one for each seed, at 60 pictures a second at least: standing, walking, flying at 50 m/s.

### How others do it

| | What they do | We |
|---|---|---|
| Minecraft | A square is made in [twelve stages](https://docs.neoforged.net/docs/worldgen/chunkgeneration), each of which says how far around it may read; one of them also writes into the eight squares around | take that what is asked of neighbours is said beforehand; nobody writes into another's square: a thing is made by the cell its middle is in |
| LayerProcGen | [Layers](https://runevision.github.io/LayerProcGen/md_ContextualGeneration.html), coarse ones first; what goes in and what comes out are kept apart, so the order of the squares changes nothing | take the layers and that rule |
| No Man's Sky | Planets made [without a stop while one is there](https://gdcvault.com/play/1024265/Continuous-World-Generation-in-No), in a row of steps from the ground to what lives on it | take the order, ground first; and we store nothing that was made |
| Unity | Scenes [cut in sections and read aside](https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/streaming-scenes.html) | have that in section 4 |
| Godot | Says [how far 32 bits carry](https://docs.godotengine.org/en/stable/tutorials/physics/large_world_coordinates.html): for somebody on foot 8 x 8 km; farther by 64 bits or by moving the middle | move the middle: our places are 64 bits everywhere but on the card |

### What is proposed

```ts
const city = madeWorld("city", {
  version: 1,
  layers: [
    { name: "street", side: 64, far: 320, land: true, aside: (ask, worker) => spawn(street(ask), { worker }) },
    { name: "houses", side: 256, far: 2000, aside: (ask, worker) => spawn(houses(ask), { worker }) },
  ],
});
const level = openMade(city, { seed: 7, game, kinds });     // a WorldLevel, as openShipped gives one
async function street(ask: Ask): Promise<MadeThings> { … }             // ask: seed, version, i, k, side, x, z. Only values
```

1. **A source of cells.** `WorldLevel` has one way in already: `fetch`, which fills a `Plot` that is wanted. A made cell comes in there, with
   the same rounds and columns (`PieceRound`) that `pieceAside` gives; budget, land first, `swap`, the book and letting go stay as they are.
   *In the way:* the head lists all cells, and who walks is asked about each. So `CellList` gets a source with two questions: which cells are
   within so far of here, and fill this one. A shipped level answers from its head; a made one counts squares, and a cell that nobody is near
   is no longer in the list. What looks at all cells (`ready`, `missing`, `holds`) asks the source too: where a cell isn't made yet
   `holds` is **false**, not true as for a place without land.
2. **The game's line has the `spawn`,** the package chooses the thread. So no function crosses to another thread, and no rule reads what lies
   on the game's side: tables go in as values or are made in the task. At most 32 squares are under way, also
   those that nobody wants any more since somebody jumped, and where there is one thread as many a picture as there is time for, two at least, but 32 behind a curtain. A cell
   nobody wants any more is thrown away when it comes. A function that throws is a cell that can't be read: told once, and `retry`.
3. **Taken over within the budget.** Today a cell that was read is unpacked between two pictures, outside of any budget, which was the dearest
   picture of the flight above (5.8 ms). It becomes a slice of `make`, for files too.
4. **Layers in place of far forms.** Each layer has its own size of square and its own distance: houses as plain blocks to 2 km, what is small in the street to 320 m.
   So nothing changes its form before one's eyes, and nothing pops at a layer's end: the haze closes before the houses end, and what is small grows in over its last metres. A layer is one of the grids that there are (64 m, 128, 256, …). Bodies come with the near layer alone.
   What is seen farther than the ground doesn't wait for it, or the ground would be made as far out as the farthest house.
5. **Loaded and made in one world** (step d). `hand`, one more option, is a shipped level, and **what is made by hand wins**: `ask.taken` lists its areas that meet the
   square, and the package leaves out what is made with its middle in one, land as well if it lies wholly inside. The land at the edge: the hand-made part ends at the
   heights that the rules give there, and the tool that ships it says where it doesn't, by more than 1 cm.
6. **The ground is a layer's land.** A height is a function of the seed and the place alone, never of the cell, and corners on an edge are
   worked out from whole numbers, `(i * n + c) * step`: so both neighbours have the same bits, whoever comes first. A test compares them.
7. **What crosses cells** comes from a coarser square, 1 km say, by a function that each cell calls for itself and the squares around it:
   main roads, districts, hills. It is worked out again by each cell, and no cell waits for another. *Left out at first:* rivers that run downhill over
   any distance, and all else that has to know more than the eight coarse squares around.
8. **The same seed, the same world** on all systems: whole numbers for chance (`part`, `branch`, which the package exports then), sums,
   products, roots, and Velt's own sine and cosine, as for `sow`. Not `pow`, `exp` or `log`, until a test on three systems says that they agree. A test
   holds the sum over the shipped bytes of 64 cells against one in the source, in the browser as well.
9. **Names.** What is many is called by layer and place, `trees@1240,-715`, as what is sown is today; a thing with values of its own by its
   square and a short word of the rules, `street.12,-7.door2`. The same in each run, so a felled tree stays felled and an opened door open by the book as it is.
10. **The book** says in its head of which world it is: `"made": { "seed": 7, "version": 1 }`. An older program keeps that word. A book of another seed is refused, in words. A seed is a whole number up to 2^53.
11. **A new version of the rules:** `ask.version` is the one that the saved game began with. Recommended: a game keeps its old rules for as long as it reads
    old saves. One that doesn't says so, and gets the new world: what has no thing of its name any more is forgotten, and nobody else is hit.
    Seams between old and new land (Minecraft [blends them](https://www.minecraft.net/en-us/article/minecraft-1-18-pre-release-1)) are left out.
12. **Choices of the player** that the rules look at: *not in the first form.* Later a few numbers for each coarse square, written into the book when it is first
    made and never changed: a street that one has seen stays as it was.
13. **Several worlds.** Two `WorldLevel`s at once share nothing, so they should work today; a test is to hold it. A picture's budget goes to the one one is in, and
    what is left of it to the next. A door calls `around` of the next world from 100 m on, and opens when `ready` says so. A book is one
    world's, so each has its own; they are saved one after the other. One file for both waits until a game needs it.
14. **Large.** On the card places are 1 mm apart at 16 km. Beyond 8 km from the middle it moves, by whole 4,096 m, in one picture: all that stands hangs
    on one object of the game. What that costs is measured first. `physics` and the book count with 64 bits, up to a million km.
15. **In a browser there may be one thread,** the one that draws. So a cell's function may take 1 ms there, as many are made in a picture as fit into its time for making (two at
    least: with one a picture a slow machine fell behind), and a rule that needs longer takes smaller squares.

### Goals

Mac (M4), 1920 x 1200 and its full size, and a real browser; median and dearest of five minutes each. No picture over 16.7 ms, ever.

| | Walking, 1.5 m/s | Flying, 50 m/s |
|---|---|---|
| The game's thread for what comes and goes, dearest picture | 1 ms | 2 ms: make 1, release 0.5, all else 0.5 |
| Cells a second (street, houses) | 0.3, 0.1 | 9, 3 |
| Aside for a cell: median, dearest | 1 ms, 4 ms; in a browser 0.5 and 1 | the same |
| Something within 90 % of a layer's distance that isn't there | never | never; at 100 m/s, or turning round at once, it may be missing behind the haze, and no picture waits |
| The card | 10 ms | 10 ms |
| Memory of the world | 60 MB | the same within 5 % after 10 km there and back |
| From the start to all that is seen | 0.5 s | |

**Measured of step a** (`packages/levels/bench/made.velt`, Linux, release by Cranelift, a shared machine, four threads; kinds that do nothing): 21,000 things in
500 squares, 16,000 of them houses with values of their own. All is there after 0.3 s, 0.13 with a curtain. The dearest `around` of 1,500 pictures is 1.3 ms at 50 m/s and 1.5 at
100; half of them cost 0.01. Nothing within 90 % was ever missing, and there and back it has as many squares as before.

**What the city taught** (`apps/endless`, step b): what stands there by the ten thousand belongs into `many`, where it is rows of numbers. 12,000 houses as things with values of their own
were some objects each that refer to others, and once a minute a picture took 15 ms, in which Velt looked through all of them. As one whole number for each house, its `seed`, that is gone,
and all is there after 0.09 s in place of 0.16. Things with values of their own are for what the player changes: doors, chests, people.

### Steps

| | What | Tests, each with its break |
|---|---|---|
| a | The source in `CellList`, `madeWorld`, `openMade`, taking over within the budget | The same cell twice, in another order and on another thread: the same bytes. Edges meet. Each walk by chance: as if all had been made at once. Shipped levels as before |
| b | `apps/endless`: streets and houses as blocks, at night and with all lights from the first day, flying and walking, a seed at the start. The bench names the ten dearest pictures and what each was doing | A picture of each layer's end. Nothing missing at 50 m/s; memory there and back; saved, closed, opened |
| c | Measured on the Mac and in a browser. Only when it holds 60: looks | |
| d | `hand`, the middle that moves, a second world behind a door | A place by hand keeps every thing; nothing jumps when the middle moves |

*Not in it:* a new file format, a second way for cells into the game, a picture that waits for a cell.

## Risks

- **Everything becomes a kind with twenty values,** and the level a bad programming language. What has conditions stays code: the file
  says *which*, not *when*.
- **The text and the shipped form differ.** So both go through one table of columns, and a test compares them for each level of ours.
- **The numbers of section 4 are aims.** If 1 ms a picture isn't enough for bodies, `physics` has to take many at once.
