# Three holes around the pool

Press **P** or **View/Back** (the small button left of centre) to play.
Press it again to return to the walk. The argument `play` starts on the tee.
**Tab** or **Menu/Start** opens settings. The hole pauses and a pull in
progress is cancelled. Close the page to resume a throw already in flight.
Starting a round cancels the dawn flight, including one still loading.
Return to the walk before pressing **C** to fly again.

Play to the **gold** basket. Silver baskets still stop a disc. **T** or the
top face button switches to the blue practice basket beside the clubhouse.
Press again to return to the same score, lie and disc.

| Hole | Par | From the mat |
| --- | --- | --- |
| Shore | 3 | Pick a side of the birch on the way to the first pin, 62 m away. |
| Cabin | 3 | A shorter throw. Go around the cabin or lift the disc over the roof. |
| Home | 4 | Throw over the pool or play along the south bank in two stages. |

The walk says in its corner for some seconds that the game is there. The game has
an afternoon's light, so that a disc is seen where it lies, and the walk its evening.
A browser lets a click take the mouse, or refuses: then the free pointer aims and
throws as it moves, with the same lengths.

The basket to play to has a bright band, and while you aim from twelve metres or
more a mark over it says how far it is.

The four numbers beside the disc are speed, glide, turn and fade. The first
choice at a lie is a putter below 20 m, midrange below 55 m and driver beyond.
Change it before pulling. The suggestion never changes a repeat.

| Action | Mouse and keyboard | Gamepad |
| --- | --- | --- |
| Choose a disc | 1 putter, 2 midrange, 3 driver | Right shoulder cycles |
| Aim and lift | Move the mouse | Left stick |
| Tilt the disc | Hold the right button and move sideways | Hold left shoulder and move the left stick sideways |
| Throw | Hold the left button, pull down and release | Hold the right trigger, pull back on the right stick and release the trigger |
| Cancel a pull | Escape | Right face button |
| Continue, take the next tee or play another round | Enter | Bottom face button |
| Replace the last throw with the same release | R | Left face button |

By finger: put one on the disc, pull it back and let go. Slide back onto the disc
and nothing is thrown. A finger beside the disc turns the aim and lifts it, a second
one tilts the disc, and a tap on the disc takes the next one. Once it lies, a tap
anywhere goes on. In the walk a tap on the words in the corner starts the game.
Practice, a repeat, the settings and the way back to the walk still take a key.

Pull further to throw faster. Pull to one side to change the line. The dots
show the initial direction only. The wind and spin decide where the disc goes.
Only the chosen basket counts. Crossing the course boundary or hitting the pool
costs a penalty throw. Play again from the previous lie. Repeating a release
also replaces any penalty it incurred.

The panel at the top left says how far it is, and while a disc flies how far it
went. At the bottom is what is in the hand: the disc, its lift and tilt, and the
power of the pull. When a putt stays in, the card of the round comes up, with par
and score of each hole and how the played ones stand against par. E means even.
Follow the dots to see the next tee. Press Enter to go there or R to repeat before
moving on. The last card stays up until you choose to play again. The window's
title says the same in a line.

Edit [the level](assets/shore.level.json) to change the route. Start at
`first` and follow each hole's `next` to an empty name. Use metres east
and south for the pin and practice basket. The mat's middle is `[x,0,z]`.
The valley supplies heights. Bounds are west, north, east and south.
Each mat points at its basket. The first one sets the map on the sign.

A disc that lands on its edge rolls on. The grass holds it back, and as it slows
it tips over by its round rim and lies. How much the grass holds is our own guess.

A throw ends when everything settles or after 16 seconds of play. At that
limit the last contact counts. The tray or chains must still support the
disc on that step. A touch earlier in the throw earns nothing.

The tee is the top of the mat. The pin is where the tee sign shows it.
Buildings, the bench and the sign stop a disc just as they stop the walker.
Play from the height where the disc came to rest, even on a terrace or roof.
If a trunk or wall is in the way, step to the nearest place with room to
stand. If there is none nearby, throw from the previous lie.
The raft keeps floating while you aim. A disc lost in the pool makes one splash.
The first version uses the ground and large rocks of the walk, solid trunks
and a steady wind with shelter. It has no branch contacts, water skips or
floating discs yet. The walk keeps its own place and the hole lasts until
leaving play.

## What a throw costs

For pictures of a whole round run
`velt run --release --backend cranelift tools/course.velt <folder> quick`
from this folder: each lie, the disc on its way, the chains when they are hit, the
way to the next mat and the last card. It plays the moves of a mouse that
`tests/golf_player.velt` has, as do `tests/golf_played.test.velt` and the robot in
the browser (`scripts/web/valley-page.sh`). `tools/drives.velt` looks for such
moves: run it again when a tee, a pin or the flight changes.

`tools/cost.velt` is for a counter of instructions: a picture of the walk, of the
tee, of a drive in the air and of chains that swing, all with the same eye.

From this folder run
`velt run --release --backend cranelift bench/hole.velt 5 1440 900 quick`.
The four arguments select rounds, width, height and looks. The program
draws off screen at full resolution and alternates the order of the two
views. Both use the same eye down the shore. One shows the walk, the other
the course and a practice putt. Only ticks starting in the basket's 480 Hz range
count towards the putt. Each link has its own pose. All 1,920 use the same
geometry and material so the renderer can draw the visible links together
in each pass. Scene draws include shadows and reflections.

Read best, median and worst separately for building a green and settling
its chains. The game does both in small pieces while the throw before is in the
air, so the next lie is ready at once. The Enter time
covers the key handler alone. The Enter frame includes that handler, one
game tick, the return camera, score and drawing through GPU completion.
Use the longest of those frames to check for a hitch. It excludes window
presentation and audio output.

## A golf disc in flight

Run `velt run src/golf/main.velt bits` here to report the first downward crossing of a
level plane by the centre. The extra rows give the binary64 bits of time and both
horizontal coordinates for comparing systems. Keep the compiler, backend and disc
data the same. A different bit is a difference to investigate. The trial does not
resolve contact with the ground.

## Model and checks

- [Wind tunnel measurements](https://shura.shu.ac.uk/14521/), figure 5 and table 1.
  Use the lift to drag ratio at zero incidence and the moment slope divided by
  the aerodynamic centre in diameters for the lift slope per degree. Estimate
  drag at zero, add a quadratic term and respect the reported peak efficiency.
  The driver's zero-angle drag coefficient of 0.029 fits the lateral path in
  figure 7. The resulting carry and turn are calibration checks. The extra
  hyzer throw uses more bank and spin at the same speed as the long drive.
  Take the driver's trim at 4°, the others at 7.5° within the reported interval.
  Outside −5° to 15° blend towards a plate. Absolute drag, this continuation,
  rim inertia and wind shelter are assumptions. The ratings are descriptive.
- [Flight and measured throws](https://doi.org/10.1007/s12283-022-00390-5).
  The pitching moment acts along the cross product of travel through the air
  and the top normal. A negative moment on a right-hand backhand tips the lift
  towards the right. Reversing the spin mirrors the flight. The rigid body
  solver handles precession. The carry trial takes sixteen steps per game tick to
  compare with twice that number. The game uses the basket clock below.
- [Gyroscope readings](https://doi.org/10.3390/proceedings2020049066) on a
  recreational flying disc show rapid damping of wobble and less spin loss
  as it subsides. We estimate the resisting torque separately across and along
  the axis, proportional to density, radius to the fourth power, air speed at
  the rim and angular speed. The coefficients in `resistance` are estimates
  for this trial. Test a disturbed throw for a full second and also check the
  undisturbed carries. A pitching moment can sustain a little wobble.
- Compare with the **simulations** in figure 7 of the tunnel paper. These use
  20 m/s at 15° above level, no bank or initial incidence, and a spin ratio of
  0.5. Against 49, 54 and 63 m, the calculated carries of 45.86, 51.14 and 60.26 m
  fall short by 6.4%, 5.3% and 4.3%. The 15% tolerance is our first acceptance
  bound. The two playing throws use [a short arm](https://blog.infinitediscs.com/best-lightweight-drivers-in-disc-golf/)
  and [an experienced drive](https://udisc.com/blog/post/discs-explained-how-when-to-throw-distance-drivers)
  as rough distance checks. Their release speeds and tolerances are our choices.

A game supplies wind and canopy cover at the disc, calls `fly` for each disc
and advances the shared world once per small step. Only the numbers trial
owns a world per throw. A picture never leads the simulation.

## At the basket

Use `velt run --release --backend cranelift bench/chains.velt` for one moving basket
beside an empty green. The trials alternate order. A sample covers one 60 Hz
tick. Report best and median for both and measure sleep separately. Aim for
at most 1.5 ms per active tick. Test centre and offset putts from 24 directions.

Catch rates belong to the clock used to measure them. The putt uses one solve
per contact search at 480 Hz near the basket and 120 Hz elsewhere. Check at
the start of each tick and allow for a fast disc reaching the rim during it.
Only contact with the steel and chains can stop the disc. The desired catch
rates by speed and offset are game design goals, not published measurements.

Use the [target dimensions](https://www.pdga.com/technical-standards/guidelines)
in E35. A strand's three joints carry two capsules. At draw time take the
positions from `world.jointFrames` so the pictured links follow the impacts.
Each row hangs from the top and carries a loose ring at the bottom. Eight
capsules make the ring. It can lift, shift and tip until it meets the pole.
The links do not collide with each other. The wire tray has a solid floor.
Use the impulse at the start of each contact for the sound.

One [basket of a tournament's kind](https://discgolf.com/wp-content/uploads/DGA-Mach-2-Pro-Spec-Sheet-2025.pdf)
has twelve inner and twelve outer chains. The [steel chain table](https://www.mostostal-met.com.pl/en/chains/technical)
gives about 0.43 kg/m for 5 mm long links. We use that linear mass.
We chose the rest without measurements of this basket. The outer and inner
rings weigh 250 and 140 g. The middle of each strand starts 40 and 30 mm
outside the straight line, respectively. Gravity takes up that slack. The
chain's friction coefficient is 0.55 and its restitution is 0.03. The 11 mm
capsule radius stands for the outer width of a link.

At 8 m/s a level putt 15 cm off centre can stay in or come out, depending
on where it meets the chains. The basket probably holds hard throws at
14 m/s more often than a real one. We have no measurements of catch rates
at known speeds and offsets for this target.

The putt trial switches from aerodynamic loads to contact alone on the first
hit. This is a short test from close up. For a full throw a skip or a deflection
can send the disc into the air again. The game must resume the loads then.
Call `supports` for a released disc once it settles, following
[rule 807](https://www.pdga.com/rules/official-rules-disc-golf/807). A passing
disc, the pole and the top cannot score. The first check uses the upward
component of contact normals. A wedge held by friction alone needs a separate
check if the normal has no upward component.
