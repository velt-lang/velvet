# What the shared core costs a window

`velvet/native` stands on `velvet/core` and the frame's graph, which a page and a server use too. The promise is that a window pays nothing for that, in sum: no
more instructions for 10,000 rows than before the core was shared, no more blocks for a control, no larger app. Here is what it came to, step by step, so that nobody
is surprised by one of them.

**Measured** with `packages/heapcount/bench/rows.velt`, as shipped, by callgrind, always against the same commit, the last before the cut. Plain: rows of tags.
Components: each row is one. Layout: with its places worked out as well. Less is better.

| After | plain | components | plain, with layout | components, with layout |
|---|---|---|---|---|
| the cut: what a component is lies in the core | +1.7 % | +1.3 % | +2.0 % | +1.0 % |
| a render does less for each element | -4.3 % | -2.5 % | -3.8 % | -1.9 % |
| the graph and the objects of the frame | -4.1 % | -2.3 % | -3.6 % | -1.7 % |
| **a window shows components of the core** | -3.5 % | -3.6 % | -3.2 % | -2.8 % |
| one class `Signal` | -5.2 % | -4.9 % | -4.6 % | -3.8 % |

**The step in bold went two ways at once:** rows that are components got about 1 % cheaper by it, and rows of plain tags 0.4 to 0.8 % dearer. It was taken as it was, as every
row stayed below what it had been before the cut.

**How sure the figures are.** The same program gives the same count to a fraction of a thousandth. But another order of the same code moves it, by up to 0.3 % between
commits that changed nothing for a window. So less than that says nothing, in either direction.

**Blocks.** One control more on a page takes no more blocks than before, also when it is drawn again. Three rows of `heapcount` (`row`, `row, styled`, `stack`) took ten
blocks more than a `<view>` until the kit handed on what stands between the tags by index: a `for…of` takes memory for each item of a list that `Array.isArray` told from a single child.

**Reached as well: the size of an app.** `apps/hello`, as shipped, was nearly 5 % larger after the cut than before it, and nearly all of that came with the step in bold. About half was from
two lines in `propsOf` that handled a component's props without their types: with them came code for every type in the program that such a value could be, also in an app that
never ran them. The rest was the core's own classes, which a window reaches from every tag now. With the props handed on by their types it is at what it was before the cut, or below, and stays there.

**Whoever changes `core`, `reactive` or `native`** counts the four rows before and after, and an app's size. What adds more than a thousandth to the size says why.
