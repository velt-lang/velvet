# castle-around

What is around the castle of [E43](../../docs/epics/E43-castle.md): rock, marsh and tide water, the flames with their sparks and their streaks on the water,
and the dust where stones break loose and land. All of it is made by code. It draws into passes that the castle has already:

* `ground(pass, eye)`: land and water beside the stones. Water has the number -2 and asks for no light of the lamps, so no ray is spent on it.
* `AROUND_COLOUR`: WGSL for the last pass: the colours of land, water and sky. The land's shape is a map that is made once.
* `step(poses, now)`: where stones break loose or land, a puff of dust begins. What becomes of it is a formula of its age.
* `look(lamps, eye)`: one ray for each flame, to the place of the water that mirrors it. Whoever has the stones traces them.
* `before(…)` and `over(pass, …)`: the dust, a quarter as wide and high as the picture, then streaks, flames, sparks and dust over it.

`plain` leaves out sparks and dust. `velt run tools/around.velt <folder>` in castle-light makes pictures of it.
