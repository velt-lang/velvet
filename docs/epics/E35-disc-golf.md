# E35 · Disc golf in the valley

## One round

From the clubhouse terrace you can see the first tee and the last basket. Choose **Walk**
for the [old walk](E28-valley.md), with the pilot, the raft and the stones as before.
Choose **Play** to take three discs. Try the putter at a practice basket beside the house.
The sign at the first tee shows the way through the trees, the distance and par.

Aim through the gap. Pull back with the mouse or stick. The length sets the power and the
line sets the heading. With a modifier the same two axes set the bank (hyzer or anhyzer)
and elevation before the pull. Release the button to throw, or cancel to reset. A faint
line shows the first few metres. The hand, the disc and the air decide the rest. There is
no random miss. Try a flatter release on the next throw and see what changed.

Watch from behind the disc, with a clear view of where it lands. Return to the player
and follow the mark to the next lie. Count each release and show penalties separately.
A putt rattles the chains. Wait for the disc to settle before filling in that hole.
The first three holes wind through the wood. The next three follow the stream. Cross
the bridge to the last three, with a safe way round the pool or a long throw over it.
Finish back on the terrace. Compare the nine scores with par and the best round. Play
again against the ghost of that round, or just walk home.

## A short round before nine

Play three holes from [one level](../../apps/valley/assets/shore.level.json).
The file names the first tee, the bounds and the practice basket. Each hole
gives the mat, pin, par, advice from the tee and the next hole by name.
Reordering lines cannot change the route.

1. **Shore** goes from the clubhouse past the birch. Choose a side of the
   trunk before the long drive.
2. **Cabin** is shorter. The cabin at the far end of the way stands on the
   direct line. Go wide of the corner or lift the disc over the roof.
3. **Home** looks back across the pool. Try to carry the water with the
   driver or make two shorter throws along the south bank.

After the chains settle, show the throws and penalties for this hole beside
the earlier scores. Point to the next mat and give the distance. Enter or
the bottom button takes the player there. Until then a repeat replaces the
last result. Keep the final card in view until the player starts another
round. Practice beside the clubhouse leaves the round alone.

## What decides a throw

- The game records the release step, pose, velocity, spin, disc and wind. Use metres,
  kilograms, seconds and radians. One [fixed clock](E17-games.md) runs the round. Draw
  between steps. Neither picture rate nor [graphics settings](E29-graphics-settings.md)
  can change the lie. Keep E28's four rules, including the walk's cost and showing
  progress during loading.
- Subtract the local wind from the disc velocity. Wind weakens near ground and under
  trees. The disc and grass ask the same field. Take the angle between the flow and
  the disc plane. Multiply half the air density times relative speed squared by disc
  area and the lift and drag coefficients. Lift is perpendicular to travel through
  the air. Drag opposes it. For the pitching moment multiply by diameter too. Apply
  that torque to the spinning body. As the disc rises then falls, the angle can pass
  through the point where the moment changes sign. The bank can reverse and so can
  the sideways force. Never steer the disc along a drawn S.
- Keep our own putter, midrange and driver. Speed, glide, turn and fade describe the
  results for the player. Keep dimensions, inertia and aerodynamic curves separately.
  Label fitted values and assumptions, particularly beyond the angles tested.
- The ground that holds feet also meets the rim. A low fast hit can skip, a flatter
  landing slides, an edge can roll downhill. Friction must bring a disc to rest on
  level ground. Sweep against trunks, limbs, roofs and other discs. Bend the path and
  take speed out according to how much foliage the disc traverses. A fork can hold it.
  At water use the normal speed and bank to test a skip, then displacement, mass and
  current to float or sink it. The course marks out-of-bounds water separately.

## The basket

Use the [PDGA Championship dimensions, table and figure 4](https://www.pdga.com/technical-standards/guidelines)
and [target measurements](https://www.pdga.com/technical-standards/target-certification-request).
In centimetres, put the tray rim 82 above grade, inside diameter 66, inside depth at
least 18 within 5 of the rim. Allow no opening over 18 in the sides or bottom. Leave
51 clear to the support, diameter 57. Use a solid band 8 high and a central pole 5
across, both design choices. Hang 12 outer and 12 staggered inner strands. Keep these
dimensions in one place for the picture and the bodies.

Try three short capsules per strand with ball joints at the top and between them.
Attach the feet to sliding rings around the pole. Draw individual links along the
pieces. Match the mass of the links they replace. A disc pushes the strands and they
push back. Let it slip through a gap, rebound off the band or pole, hang, or drop
into the tray. Let the chains swing on. Use the contact impulse for the sound, once
per impact. A sleeping basket does no work until a body can reach it.

[Rule 807](https://www.pdga.com/rules/official-rules-disc-golf/807) decides the score.
After release and rest, check actual support by tray or chains below their support.
A disc wedged in the tray side counts. A strike, a disc on top and a fly-through do
not. There is no catch volume. For a disc in a bush or on a roof apply
[805.01](https://www.pdga.com/rules/official-rules-disc-golf/80501) to find the playing
surface. For marked out-of-bounds take a penalty throw and offer the previous lie or
the legal metre from the last point in bounds under
[806.02](https://www.pdga.com/rules/official-rules-disc-golf/80602/).

## Pieces and proof

1. **Flight in numbers.** Start in the game's own folder, `apps/golf`, with just math
   and physics. The solver already turns unequal axes under spin. Compare free spin
   and a known torque with angular momentum, then compare two step sizes. Done when
   a flat right-hand backhand turns right and fades left, reversing spin mirrors it,
   a less stable driver turns more, and ranges and lateral travel are checked against
   the throws below. Record the first ground crossing. Compare the same trace across
   systems. No energy gain in still air. Each test must notice a named break.
2. **Hits and chains**, in parallel after the release and contact data agree.
   `velvet/scene3d/physics` has cylinder hulls, ball joints, sleeping and fast bodies. Its
   shape cast holds the orientation fixed. Test a spinning rim between steps before
   relying on it. Put any missing general collision or joint support in physics,
   separately. Done when a 30 m/s disc cannot pass through a trunk, pole, band or
   tray even grazing it, the ground and water cases above work, and two discs collide.
   Putts to the centre from all sides must stay in. Record how often twice that speed
   at the pole edge spits out. Check settling in seconds and three discs at once.
   Time an active basket beside no basket, best and median per step, aiming below
   0.5 ms. Check the sleeping cost separately.
3. **One playable hole.** Bring the game code into `apps/valley`. Use game input and
   the follow camera, with sequences for the view back to play. Done when someone
   can play from tee to score with mouse or pad, repeat a release and see the same
   lie, including a miss and a penalty. Try this before committing to the other holes.
4. **After the play trial.** Lay out nine holes in [level files](E26-levels.md).
   Each names tee, basket, par, bounds and next tee. In parallel, build the scorecard,
   menu, pause and best-round replay, the grass and impact sounds, and the figure's
   throw timed to release. The buildings can start with the first tee. Give the
   clubhouse a level approach, cabins beside the wood clear of the line, a bridge
   over the stream, benches behind tees and signs off the throwing side. Supply
   footprint, roof and rail colliders and safe standing places with the models.
   Done when the round can be paused, resumed and replayed from the terrace, and
   Walk still passes its pictures and bench.
5. **Later, other players.** Follow [E32](E32-online.md). Save the course version,
   wind, releases, bodies, chains, scores and order of events. Compare restored play
   with uninterrupted play, including a chain strike. Until the traces agree across
   builds, let the server settle the lie and send the result.

## How others do it

- [Disc choice in a valley](https://discgolfvalley.se/news/swzfaqod99hizqopcwiu)
  remembers a player's choice at a tee or distance and otherwise uses range.
  Start with range alone. Show the selected disc and let the player change
  it before pulling. A repeat keeps the exact release.
- [A golf round on screen](https://www.sky-trak.com/pdf/e6golf.pdf#page=8)
  shows distance, wind and score and offers a flyover and the next hole.
  Give the next tee a direction and distance while the player reads the card.
  Let them choose when to go, with no timer.

- [Wind tunnel study, figures 5 and 7](https://shura.shu.ac.uk/14521/) measured lift,
  drag and moment from −5° to 15°. Its *simulation* launches at 20 m/s, 15° up,
  zero angle of attack and bank, spin ratio 0.5, mass 177 g and diameter 214 mm.
  At launch height again its putter, midrange and driver travel 49, 54 and 63 m.
  Use these as checks, with the rightward bend and the driver's return.
- [Computed flow and an open flight model](https://doi.org/10.1007/s12283-022-00390-5)
  compare three measured throws and vary speed in simulation. At 21 m/s one driver
  turns over while the other holds left. [Two-camera throws](https://doi.org/10.14288/1.0398359)
  show how to check both views and how uncertain coefficients fitted to a path can be.
  Use [short throws](https://blog.infinitediscs.com/best-lightweight-drivers-in-disc-golf/)
  under 61 m and [experienced drives](https://udisc.com/blog/post/discs-explained-how-when-to-throw-distance-drivers)
  around 122 m as playing checks, not laboratory measurements.
- [One pull](https://udisc.com/blog/post/disc-golf-gaming-hits-new-peakin-a-valley)
  makes aiming and banking accessible. Keep that simplicity and record the actual
  release. [Pin joints](https://docs.godotengine.org/en/stable/classes/class_pinjoint3d.html)
  let pieces swing. [Ropes](https://obi.virtualmethodstudio.com/manual/6.3/ropesetup.html)
  constrain points by distance and bend. Try jointed pieces first so the same solver
  handles both sides of a hit. Compare a string of points if the basket misses budget.
