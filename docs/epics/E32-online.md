# E32 · Online play

**Plan only.** Velvet can keep the same game rules for local and online play if we separate
a step from its picture and can put the game back at a known step. The first is partly there.
The second is the first experiment. No player count or cross-platform replay has been proved.

A game chooses who decides, how many people may join, which parts of the world they share,
how often to send changes and the cost it can afford. A few friends in one room and hundreds
spread over a valley use the same numbered inputs, stable identities, state readers and clocks.
The game supplies a policy above those parts. Each policy must declare the state it needs.

## Who decides

| Game choice | Good first use | What it needs |
|---|---|---|
| A server decides | A shared world with movement, collisions and people joining late | One simulation owns the truth. Clients predict their own movement and interpolate other people. Differences between systems are corrected. |
| Lockstep | A strategy game with many units and few commands | Everyone starts from identical state, orders the same commands and waits for each turn's inputs. Agree on arithmetic, random draws, iteration order and content. Check state regularly and recover from a difference. |
| Rollback with predicted inputs | A fighting game where a local button must take effect at once | All the lockstep guarantees plus a bounded history, cheap restore, and time to repeat several steps before the next picture. The game sets the maximum prediction window and what to do when it runs out. |

Implement the server policy first. It works before bit equality between systems is known.
A game can host that server beside one player's client or run it separately. The host can
cheat in the first case. A competitive game should use a server under its own control.
Keep peer input exchange and full rollback as later policies. An exact replay on one build
is useful for all three and insufficient by itself for either peer policy.

### One walk, from the key to the picture

Use 60 steps a second in the trial. A step has an integer number, a fixed duration and an
ordered list of commands. At entry the server gives the client the current step, its actor
id and the starting state. Estimate server time from repeated round trips. Send inputs for
a small lead chosen from the measured delay and jitter. Adjust the lead gradually.

1. Sample buttons, movement and aim once per step. Number the input and send its intended
   step. Move the local character immediately. Keep its inputs and collision surroundings
   in a ring. Predict walking against static ground and recorded moving supports first.
   A push by another person or a falling ragdoll comes from the server.
2. The server takes at most one movement input per seat and step, ordered by seat id.
   On a gap, repeat continuous controls for at most three steps, then go neutral. Clear
   button edges immediately. Close the step even when someone is late. Report through
   which input slot the server has decided, including any gaps.
3. Suppose input 83 is settled while the client is at 89. Install the server's movement
   state after 83, discard through 83, replay 84 to 89 with their recorded surroundings.
   Correct collisions immediately. Ease a small visible difference over six steps and snap
   on a teleport. If the base or support is missing, request a fresh state, stop predicting
   and resume from that state. Cap the trial at 32 stored steps and 12 replayed per update.
4. Send states 20 times a second. Draw others between two received states around a time
   initially 100 ms behind the newest received server time. Advance this clock smoothly,
   adjusting the buffer for jitter. Blend positions and take the short turn. Hold the last
   pose on underrun and count it. Never blend across a new life, level or teleport.

## What we have to separate

By inspection of [rule 5](E19-engine.md) and the packages, before a server build:

- [Game](../../packages/game/src/game.velt) already orders input, `before`, physics and
  `after`. It imports `Event` and `Window` and its package requires `velvet-platform`.
  Extract that step order and the part hooks into a small package with no platform dependency.
  Keep window input, pictures, inspector output and the wall clock in adapters. The server
  supplies commands and calls one step at a time. On overload, cut outgoing work first,
  bound catch-up and report missed deadlines. Never enlarge the physics step.
- Math, physics, ways and levels have no window or GPU dependency. Levels uses native file
  access. [Crowd](../../packages/crowd/src/crowd.velt) imports `Part`, `Lines` and `Inspector`
  from game. Its steering should use the step hooks, with debug drawing in the client.
  Give ways the same navigation data on both sides. Commit paths and cell arrivals at
  numbered boundaries. Record the results of work done on other threads if order matters.
- Figure and ragdoll import scene3d, which depends on GPU and media. Start the server with
  [Character](../../packages/physics/src/character.velt) and collision shapes. Split the
  decisions to walk, stagger, fall and rise from the model and animator. Bake joint lengths,
  limits, hit shapes and any motion needed by the rules as data. A server needs the physical
  joints of a doll that can block a door. A decorative doll can stay entirely on the client.
- [Level loading](../../packages/levels/src/world.velt) today takes one eye and a budget per
  picture. Load the union of active players' simulation cells, reachable neighbours and
  persistent jobs. Count users of shared cells. Build physics and game data without meshes,
  textures or sounds. Keep a player at a boundary until its collision data is ready.
  Each client separately preloads scenery for its eyes and any camera flight.

Build a Linux server program with only the step, simulation, data and transport dependencies.
Check the linked libraries and run with no display, GPU or audio device. Run a scripted join,
walk, door change and leave. Compare the step log with the same commands in a windowed game.

## A rule for packages starting now

For everything that can change the next step, define a versioned state and test the following
round trip. Finish step A, write into a caller-owned buffer, run to B, read A back, give it
the same commands and compare every step to B. Restore into a fresh instance as well.
Take a copy only between steps with jobs joined. Keep immutable data by content id.
Give each live thing an id and a generation so a late message cannot move a replacement.

Keep two representations. A **local checkpoint** preserves all bits needed to continue.
A **network state** contains fields this receiver may see, with a stated precision. Each
package names its changed fields and how to apply additions, edits and removals to a known
base. Applying a difference to A must give the same visible values as sending B in full.
A rounded position received from the network cannot stand in for the solver's checkpoint.

| Owner | Keep for a restart | Give another player |
|---|---|---|
| Physics | World settings, body and collider slots, generations and reuse order, shapes, transforms, velocities, forces, sleeping groups, joints, cached impulses, contacts and pending events. Preserve traversal order or prove an identical rebuild. | Creation and removal, pose, velocity, sleep and relevant interactions. |
| Character | Ground body and local support point, expected support position, flight, velocity, facing, leap and contact state. | The owner gets enough to resume movement. Others get the pose and action. |
| Figure and ragdoll | Action, timers, target movement, pushes, muscle and drive state, body bindings and any poses used by physics. | Action and phase, root, and selected physical joints while they matter. |
| Crowd and ways | Navigation revision, route and cursor, link progress, queued requests in order, waiting and avoidance state. | Movement and visible intent. Server-only goals stay private. |
| Level and Book | Level revision, running clock, loaded simulation cells, edits by id including removals and timers. | The permitted changes since that receiver's acknowledged revision. |

[Book](../../packages/levels/src/book.velt) already saves differences as `text` and reads
them with `Book.from`. Its `changes()` drains one list. Read it once into a bounded journal
and give each connection a cursor. Send a fresh cell if the cursor falls behind the journal.
Include things that went away. A missing update never means a deletion.

- **E26 levels.** Pin the level, generator version and seed. Derive a stable id and random
  stream per cell and item using [the seed helpers](../../packages/levels/src/chance.velt).
  Changing load order must give identical ids. Check collision data against the server's
  content revision. A different generator needs the baked data or the join fails.
- **E30 characters.** Keep chart state, clip clocks, rates, blends and the moment cursor.
  Root motion is opt-in and advances once per step. Save the foot contacts and corrections
  if they affect play. Purely visual feet can be rebuilt locally.
- **E31 sequences.** Give each run an id, start step, rate, playhead, branch and skip decision.
  The server decides shared skips and `onSkip` events. A late join samples the current state.
  Tag moments by run, key and crossing number. Replaying a step must never grant the same
  reward twice or repeat a sound. Camera, subtitles and language stay local.

No complete checkpoint reader and writer was found for these simulations. In particular,
[World](../../packages/physics/src/world.velt) has previous transforms for drawing.
Those omit the contact and joint history needed to step again.

## Sending a step

There is no multiplayer transport in the game packages. Velt supplies TCP, UDP, TLS and
WebSocket. For native play use a maintained [QUIC transport over UDP](https://www.rfc-editor.org/rfc/rfc9000.html)
with [TLS protection](https://www.rfc-editor.org/rfc/rfc9001.html) and negotiated
[unreliable datagrams](https://www.rfc-editor.org/rfc/rfc9221.html). Require a verified server
identity and a completed handshake before accepting game commands. Disable early game data.
The transport owns keys, loss recovery for streams, pacing and congestion control. Prove a
binding on all three systems. In step 4, compare latency, memory and throughput and review
each provider's licence. Adding the dependency requires the project owner's approval
based on those measurements and terms. The simulation also takes a local transport for
repeatable tests.

| Delivery | Contents | On a delay or loss |
|---|---|---|
| Datagrams to the server | Numbered inputs, two new and two previous at 30 sends/s, plus the last applied state id | Discard duplicates and expired slots. Actions that must arrive also have a reliable id. |
| Datagrams to the client | Step, settled input, base id, owner correction and nearby changes | Prefer the newest usable state. Send differences only against an acknowledged base. On a missing base ask for a full update. |
| Reliable ordered streams | Join, schema, spawn and removal, durable actions and results, Book revisions, full cell data | Separate control from bulk transfers. Bound both queues. Tag actions for deduplication across retries. A reconnect gets a fresh baseline. |

An update can overtake a spawn on another channel. Ignore unknown generations until creation
arrives with a complete state. Keep removals until acknowledged. Give each newly visible
actor a baseline. Each smaller update must be usable independently of other datagrams in
its batch. When full, discard obsolete movement and reduce the update rate before queueing.

**Who receives what.** Index by cell, then check distance, ownership, team and visibility
rules on the server. Include supports and likely interactions just beyond the boundary.
Use a wider exit radius to avoid repeated creation at the edge. Prioritise threats and
moving supports, then rotate through older low-priority updates. A game sets the radii,
maximum age, number of records and bandwidth. If the required set cannot fit, report it
and change those choices or admission limits. Never silently omit a collision that the
client must predict.

### Example budget, before measurements

Use at most 1,200 bytes of UDP payload in the trial. Limit the application datagram to the
smaller of 1,100 bytes and what the transport permits. Split at record boundaries. Budget
96 bytes per packet for IP, UDP and protected transport overhead combined. Measure actual
sizes, including acknowledgements, reliable traffic, setup and retransmissions, separately.

- Upstream per client is `30 × (96 + 16 + 4 × 12) = 4,800` bytes/s. The 16-byte header
  includes step and receipt numbers. The 12-byte input holds axes, aim, buttons and sequence.
- Downstream is `20 × (96 + 16 + 48 + 24 × neighbours)` bytes/s for the simple walking
  trial. Reserve 48 bytes for the owner. A 24-byte neighbour has a 4-byte id, 2-byte
  generation, 2-byte cell reference, three 2-byte local coordinates in centimetres, 2-byte
  yaw, three 2-byte velocity components and 2 bytes of action and phase. Use a full record
  for overflow or a changed support. Never wrap an id into a live generation.

| Players in trial | Updated neighbours per client | Down per client, kB/s | Server in, kB/s | Server out, kB/s |
|---:|---:|---:|---:|---:|
| 16 | 15 | 10.40 | 76.8 | 166.40 |
| 64 | 32 | 18.56 | 307.2 | 1,187.84 |
| 200 | 32 | 18.56 | 960.0 | 3,712.00 |

Decimal kB. These are sample workloads, with one state packet per send and no compression.
32 is a choice for this trial. Put all 200 together as a second workload. At the 1,100-byte
application limit, each packet fits 43 neighbours. Updating all 199 needs five packets per
send. Repeating the header and owner on each gives `20 × (5 × 160 + 199 × 24)`, or 111.52 kB/s
per client and 22.304 MB/s out of the server. Compare that with rotating 32 records per
send under the original budget. Report the resulting age of each priority class.

### What Velt would need

`velt/net/udp` exposes `bindUdp`, `sendTo` with a string address, `recvFrom(max)` returning
a `Datagram` with a byte array and sender string, broadcast and close. The native sockets
already use the async reactor. For a provider that uses these sockets, ask for the following
public operations where the transport cannot supply them itself.

- Receive into reusable storage with the original length or a truncation flag, a numeric
  endpoint and a monotonic arrival time. A short buffer must never turn a prefix into a
  valid command. Until then receive one byte beyond the limit and reject excess or error.
- Bounded batch receive and send with reusable endpoints, an explicit queue-full result
  and cancellation or a deadline for idle reads. Closing currently lets in-flight work finish.
- Socket buffer limits and drop counters. Measure copies, allocations and address conversion
  at the trial rates before asking for faster paths.

The current UDP API supplies no encrypted datagram session. A provider with its own sockets
could avoid those additions. Keep its interface limited to authenticated connections, bounded
streams and datagrams, deadlines, negotiated sizes and counters.

### Trust and limits

A game supplies an endpoint from its lobby, a short-lived join ticket, a server check that
binds it to the match and seat, and hooks for admission, leave and match results. Accounts,
matchmaking, provisioning and hosting stay with the game. Expire the former connection on
rejoin. Verify protocol and content versions before sending the world.

Accept intentions only. The server checks ownership, legal transitions, movement, reach,
cooldowns and resources from its own state. It decides hits, rewards and changes to the Book.
Limit pending handshakes globally and by source. Require address validation before large
replies. Enforce both byte and message budgets per connection and across the server.

For the trial, allow four input records per packet, at most 12 steps ahead, 60 input
datagrams/s per connection, a 4 KiB control record and 64 KiB of queued reliable game data
per peer. Stream larger cells in bounded chunks with a total size and deadline. Check lengths,
counts, numeric ranges, finite values, ids, generations and remaining bytes before allocating
or applying anything. Decode into fixed scratch space. Reject the entire invalid message,
limit diagnostics and disconnect persistent offenders. Never run names or load paths supplied
by a peer. Feed malformed, duplicate, stale and oversized data through the same reader and
check that state, memory limits and the next valid command survive.

## Trial and delivery order

Sizes estimate the work relative to a small package change. S is one focused change, M
spans a package and its fixtures, L needs several independently reviewed changes. Counts
are planned measurement points. The game sets its own limits from its own results.

| Step | Size | What to show and measure | What the game chooses |
|---|---|---|---|
| 1. Physics restart | M | No players. One small scene, 600 steps, three systems. Exact comparison below. | Required replay scope and supported builds. |
| 2. Headless steps | M | One scripted player on Linux, then 16. Compare step logs, dependencies, memory and deadlines. | Tick rate, simulation parts and assets. |
| 3. Commands and states in memory | M | Two clients, then 16 scripted players. Measure restore, replay and bytes per state with seeded delay. | Authority, predicted parts, history length and precision. |
| 4. Protected transport | L | Two windows and a server, then 16 clients. Measure join, loss, corrections and queue peaks. | Provider, identity service, admission and bandwidth. |
| 5. Levels and interest | L | 16, 64 and 200 simulated clients spread out and packed together. Measure cell churn and traffic by priority. | Visibility, persistence, density and acceptable update age. |
| 6. Other policies | L each | Start with two rollback peers and four lockstep peers. Measure worst replay burst and turn wait. | Whether the game needs either, delay and fallback rules. |

**First experiment.** Extend the [physics repeatability fixture](../../packages/physics/tests/world.test.velt).
It currently repeats 200 steps in one program and compares text for position, rotation and
velocity. [Thread tests](../../packages/physics/tests/threads.test.velt) also compare schedules.
Velt provides sine and cosine in `std/lang/math/trig.velt`. There is still no evidence here
of identical whole steps across systems.

Use one floor, a moving support, two touching boxes and a joint. Record the same 600 fixed
inputs as bytes. Copy state after step 300, then remove and reuse a body slot and wake a
sleeping body. Restore and repeat 301–600. Compare every step's fields and ordered events
against uninterrupted play, including the first step after restore. Write fields in a
defined order and byte order, preserving float bits and excluding padding and addresses.
Run the same trace on macOS, Windows and Linux with the same compiler revision, backend
and settings. Report the first different step, field, two bit patterns, checkpoint bytes
and copy, restore and replay costs. Omit a nonzero joint impulse and require a failure.
Keep the first copy internal to this fixture. A local mismatch blocks prediction of that
state. A cross-system mismatch blocks peer replay for those builds.

**Playable trial.** In the dolls' room walk up stairs, meet at a moving box, open a door,
leave and rejoin. The local walker responds on the next step. The other walks smoothly a
little behind. The server settles who moved the box and the door opens once on both sides.
Run a clean control and a seeded link in each direction with 50 ms one way (100 ms round
trip), uniform jitter of ±20 ms and 5% independent packet loss. Use separate random streams
per direction, log delivery order and replay from a virtual clock. Include a lost baseline,
a duplicated door request and an interruption longer than the history.

Run 60 seconds of identical commands. Require one door event, no stale actor after rejoin,
no double effects on replay, identical delivered traces for the same seed and agreement
within one position unit after movement stops and the final state arrives. Target a 95th
percentile local walking correction below 5 cm away from collisions and fewer than 1% remote
buffer underruns after warmup. Report collisions separately. For each load report best,
median and 95th percentile step cost, worst replay burst, missed deadlines, bytes both ways,
peak retained memory and queue drops. At 60 Hz a step has 16.67 ms including game logic.
Publish results with scene, density, rates and build settings before suggesting a capacity.

## How others do it

- [Unity Netcode for Entities](https://docs.unity.cn/Packages/com.unity.netcode@1.3/manual/prediction.html)
  repeats fixed steps for predicted entities and warns about the cost. Start with one local
  character and time the worst correction.
- [Unreal actor relevancy](https://dev.epicgames.com/documentation/en-us/unreal-engine/actor-relevancy-in-unreal-engine)
  chooses actors per connection by rules including ownership and distance. Use cells to find
  candidates before applying the game's rules.
- [Godot multiplayer channels](https://docs.godotengine.org/en/stable/tutorials/networking/high_level_multiplayer.html#channels)
  separate traffic that can wait independently. Keep bulk cell transfers off the control stream.
- [Server reconciliation](https://www.gabrielgambetta.com/client-side-prediction-server-reconciliation.html)
  numbers commands and repeats those still outstanding. [Entity interpolation](https://www.gabrielgambetta.com/entity-interpolation.html)
  explains why remote players can be drawn in the recent past. Together these set the first trial.
- [Deterministic lockstep](https://gafferongames.com/post/deterministic_lockstep/) explains
  the need for exact agreement. [GGPO](https://www.ggpo.net/) and the
  [rollback walkthrough](https://arstechnica.com/gaming/2019/10/explaining-how-fighting-games-use-delay-based-and-rollback-netcode/)
  show how guessed input is corrected by replay. Make the cost and repeatability visible
  before offering that choice.
