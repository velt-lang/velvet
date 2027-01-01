// What a page's files are written with. transform.mjs makes calls of `block`, `template`, `child` and `spread` of their JSX, and of `model` where a tag has one.
//
//     const _t0 = template(["p", { class: "a" }, [["title", 0]], ["Hello ", 1]], [2, 0]);
//     block(_t0, [title, name], key)          `_t0.still` where nothing in it can change
//     child(Row, { ...spread(props), id: 1 }, key)
//
// An element is [tag ("" for a fragment), its fixed attributes, [name, hole] of the others ("..." is a spread), its children: a text, a hole's number or an
// element]. For each hole its kind: 0 anything that JSX shows, 1 a text, 2 an attribute, 3 a handler, 4 a `model`; a template with one of kind 4 is given `model`
// as its third argument, so that a page without any has nothing of them in its script.
//
// So too the names of a context that only some pages need, those of the second part below. A file, with JSX or without, in which one of them stands as a
// word gets a line before its own code, `uses({ inject, useData });`, which gives it to every context of the page. One too many costs its bytes, one too few is
// an error when it is called: so a word in a comment counts, and a name that is put together from pieces is for nobody.

export { block, template } from "./block";
export { bindModel as model } from "./model";
export { child } from "./part";
export { spread } from "./props";

export { uses } from "./cx";
export { useData } from "./data";
export { errorScope } from "./errors";
export { expose } from "./ref";
export { onSleep, onWake } from "./sleep";
export { inject, provide } from "./stores";
export { watch } from "./watch";
