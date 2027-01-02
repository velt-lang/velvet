// cabins: the cabins themselves, in words and numbers. The server fills its store with them at the first start; a page asks the server and never this file.
// (Lakes, hills and guests are made up. The pictures are made by velvet/3d: tools/.)

import type { Cabin, Picture } from "./lines";
import { picturesOf } from "./pictures";
import { BY_THE_LAKES } from "./written/lakes";
import { ON_THE_LAND } from "./written/land";

/** What is written here; its pictures are in pictures.ts. */
export type Written = Omit<Cabin, "pictures" | "picture">;

/** Our own order: water and wood, large and small by turns. */
const ORDER: readonly string[] = [
  "heron-point",
  "birch-hollow",
  "lantern-house",
  "otter-landing",
  "the-woodcutter",
  "mirror-cabin",
  "fern-and-stone",
  "first-light",
  "pine-loft",
  "quiet-bay",
  "the-ferryman",
  "amber-lodge",
  "moss-and-ember",
  "north-star",
  "reed-house",
  "the-beekeeper",
  "driftwood",
  "two-oars",
  "the-schoolroom",
  "cloudberry",
  "evening-side",
  "stonecrop",
  "the-orchard",
  "last-cabin",
];

/** All of them, as the store begins with them. */
export function allCabins(): Cabin[] {
  const all = [...BY_THE_LAKES, ...ON_THE_LAND];
  return all.sort((a, b) => ORDER.indexOf(a.slug) - ORDER.indexOf(b.slug)).map((one): Cabin => {
    const pictures: Picture[] = picturesOf(one.slug);
    return { ...one, picture: pictures[0], pictures };
  });
}
