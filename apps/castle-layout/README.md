# castle-layout

The castle of [E43](../../docs/epics/E43-castle.md) as numbers: 10,000 loose stones by courses, and 93 torches on them. It has no dependency: whoever draws
it, lights it or lets it fall takes the same one.

```ts
import { castle } from "castle-layout";

const { poses, halves, parts, torches } = castle();
```

* `poses`: eight numbers for each stone: its middle, a 1, and how it is turned (a quaternion: x, y, z, w). The ground is at y = 0.
* `halves`: three for each: half of its sides along its own x, y and z.
* `parts`: towers, walls, gate, steps, beacon and causeway, each with its first stone and its count.
* `torches`: the stone (from 0), the flame's place along that stone's own axes, and how strong it is. The first is the beacon.

A course is 0.4 m high, and each stone lies on those below without a gap. Beside each other they are 6 mm apart. Walls and towers are an English
bond: in each second course the stones go through the whole wall, and at a corner the two sides take turns. Towards positive z is outside, where one comes from. `velt run tools/plan.velt` says how
many stones each part has.
