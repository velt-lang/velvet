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
