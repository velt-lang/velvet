# velvet/layout

Where boxes go: flexbox and grid over a tree of nodes, which is a table whose rows are named by numbers. `velvet/native` lays its elements out with it;
by itself it is for whoever draws something of their own.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/layout
```

```ts
import { layout, LayoutStyle, points, Tree } from "velvet/layout";

function main() {
  const tree = new Tree();
  const [page, left, right] = [tree.create(), tree.create(), tree.create()];
  const row = new LayoutStyle();
  row.row = true;
  tree.setStyle(page, row);
  const fixed = new LayoutStyle();
  fixed.width = points(80.0);
  tree.setStyle(left, fixed);
  const rest = new LayoutStyle();
  rest.grow = 1.0;
  tree.setStyle(right, rest);
  tree.insert(page, left);
  tree.insert(page, right);
  // (The last one measures text: how wide and high it is in a given width. Here there is none.)
  layout(tree, page, 300.0, 100.0, (_, _wide) => [0.0, 0.0]);
  console.log(tree.x[right], tree.width[right]);
}
```

```text
80 220
```
