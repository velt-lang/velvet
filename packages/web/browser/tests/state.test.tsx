// web: a Map and a Set in a followed object. (What objects promise stands in the tests of velvet/reactive/frame.)

import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

test("a Set and a Map can all that they can without being followed", async (root) => {
  let all!: { tags: Set<string>; by: Map<string, { n: number }> };
  const seen: unknown[] = [];
  await shown(component(({ signal }) => {
    all = signal({ tags: new Set(["a", "b"]), by: new Map([["x", { n: 1 }]]) });
    return () => {
      const { tags, by } = all, more = tags as unknown as { isSubsetOf(of: Set<string>): boolean; union(of: Set<string>): Set<string> };
      const each: unknown[] = [];
      by.forEach((v, k) => each.push(k, v.n));
      seen.push([more.isSubsetOf(new Set(["a", "b", "c"])), [...more.union(new Set(["z"]))].join(""), [...tags].join(""), [...by.keys()].join(""), [...by.values()].map((v) => v.n), [...by].map(([k, v]) => `${k}${v.n}`), each, by.size]);
      return <p />;
    };
  }), root);
  const step = async (run: () => void): Promise<number> => { const n = seen.length; run(); await settled(); return seen.length - n; };
  same(seen, [[true, "abz", "ab", "x", [1], ["x1"], ["x", 1], 1]]);
  same([await step(() => all.tags.add("d")), seen.at(-1)], [1, [false, "abdz", "abd", "x", [1], ["x1"], ["x", 1], 1]]);
  // A value that comes out of it is followed as well.
  same([await step(() => { all.by.get("x")!.n = 2; }), (seen.at(-1) as unknown[])[5]], [1, ["x2"]]);
  same([await step(() => { all.tags.add("d"); all.by.delete("nobody"); }), await step(() => all.tags.clear()), (seen.at(-1) as unknown[])[2]], [0, 1, ""]);
  same([await step(() => all.tags.clear()), await step(() => { all.by.clear(); }), (seen.at(-1) as unknown[])[7]], [0, 1, 0]);
});

test("arrays in a Set, and as the values of a Map, come out as themselves, followed", async (root) => {
  let all!: { pairs: Set<number[]>; by: Map<string, number[]> };
  const seen: unknown[] = [];
  await shown(component(({ signal }) => {
    all = signal({ pairs: new Set([[1, 2]]), by: new Map([["x", [3]]]) });
    return () => {
      const sums: number[] = [];
      for (const p of all.pairs) sums.push(p[0]);
      for (const [, v] of all.by) sums.push(v[0]);
      for (const v of all.by.values()) sums.push(v[0]);
      for (const [p, q] of all.pairs.entries()) sums.push(p[0] + q[0]);
      seen.push(sums);
      return <p />;
    };
  }), root);
  const [pair] = all.pairs, [[, value]] = all.by, [[key, again]] = all.pairs.entries();
  same([all.pairs.has(pair), pair === key, key === again, value === all.by.get("x")], [true, true, true, true]);
  pair[0] = 5;
  await settled();
  value[0] = 7;
  await settled();
  same(seen, [[1, 3, 3, 2], [5, 3, 3, 10], [5, 7, 7, 10]]);
});
