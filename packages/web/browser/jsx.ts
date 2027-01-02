// What the JSX of a page is written with: transform.mjs makes calls of `block`, `template`, `child` and `spread`.
//
//     const _t0 = template(["p", { class: "a" }, [["title", 0]], ["Hello ", 1]], [2, 0]);
//     block(_t0, [title, name], key)          `_t0.still` where nothing in it can change
//     child(Row, { ...spread(props), id: 1 }, key)
//
// An element is [tag ("" for a fragment), its fixed attributes, [name, hole] of the others ("..." is a spread), its children: a text, a hole's number or an
// element]. For each hole its kind: 0 anything that JSX shows, 1 a text, 2 an attribute, 3 a handler, 4 a `model`, 5 a `style`, 6 a spread, 8 a `ref`, 12 `open` of a `<dialog modal>`, 16 an `html`. What does the last
// five is given to the templates that have one, by its kind, so that a page without any has nothing of them in its script:
//
//     template(["input", {}, [["...", 0], ["model", 1]], []], [6, 4], { 4: model, 6: attributes })
//
// What stands between a component's tags is its `children`: one thing as it is, several as `written([a, b])`, which says that they are no list of rows.
//
// A tag with a spread has one hole of kind 6 for all of its attributes, handlers among them, but `key` and `model`: an object in the order of the source,
// so that what stands later wins: `<a title="x" {...others} href={to}>` gives `{ "title": "x", ...others, "href": to }`. It is the
// first of the tag's holes, so that an input has its `type` and its `value` before its `model` is bound. A `style` is of kind 5 only when its value is an
// expression; a text is a fixed attribute as any.

export { block, template } from "./block";
export { bindModel as model } from "./model";
export { elementRef } from "velvet/core/page/ref";
export { modalDialog } from "./dialog";
export { rawHtml } from "./trusted";
export { child } from "velvet/core/page/part";
export { written } from "./list";
export { spread } from "velvet/core/page/props";
export { raw } from "./raw";
export { setAll as attributes } from "./spread";
export { setStyle as style } from "./style";
