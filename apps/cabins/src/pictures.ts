// cabins: which pictures a cabin has. Each was made by velvet/3d; a file may be seen at two cabins of one shore, and never on two cards side by side.

import type { Picture } from "./lines";

const SEEN: Record<string, string> = {
  "cabin-day": "A small log cabin among birches and ferns, by day",
  "cabin-evening": "The same kind of cabin in the last light, with a lamp behind its window",
  "lodge-day": "A long log house with a porch, by day",
  "lodge-evening": "A long log house in the evening, four of its windows lit",
  "lodge-water": "A stream running into the lake at dusk, a lit house beyond it",
  "pool-day": "Mossy boulders at the lake, by day",
  "dawn-1": "The lake in the middle of the forest, from above, at dawn",
  "dawn-2": "The round lake between firs and birches, from above, at dawn",
  "dawn-4": "Birches in the mist on the far shore, and all of them again in the water",
  "dawn-6": "The far shore in the first sun",
};

const FIRST: readonly string[] = [
  "lodge-evening",
  "cabin-evening",
  "dawn-4",
  "cabin-day",
  "lodge-water",
  "lodge-day",
  "pool-day",
  "dawn-2",
];
const OWN: Record<string, readonly string[]> = {
  "lantern-house": ["lodge-evening", "lodge-water", "dawn-4", "lodge-day", "dawn-2"],
  "the-woodcutter": ["cabin-evening", "cabin-day", "pool-day"],
  "heron-point": ["lodge-water", "dawn-6", "dawn-4", "cabin-evening"],
};

/** The card's first. (Who has none of its own yet gets some of its place, by its name, so that they stay the same.) */
export function picturesOf(slug: string): Picture[] {
  let sum = 0;
  for (let i = 0; i < slug.length; i += 1) {
    sum = (sum * 31 + slug.charCodeAt(i)) % 9973;
  }
  const files = OWN[slug] ?? [0, 3, 6, 1].map((more) => FIRST[(sum + more) % FIRST.length]);
  return files.map((file): Picture => ({ file, seen: SEEN[file] ?? "" }));
}
