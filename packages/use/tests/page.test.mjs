// velvet/use, a page's half: node --test. The same steps as tests/form.test.velt has for the other half. $COMMON_NODE: the folder with esbuild.

import assert from "node:assert/strict";
import { createRequire } from "node:module";
import { test } from "node:test";
import { fileURLToPath } from "node:url";

const { buildSync } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const entry = fileURLToPath(new URL("../browser/lib.ts", import.meta.url));
const { outputFiles } = buildSync({ entryPoints: [entry], bundle: true, write: false, format: "esm", target: "es2022" });
const { useForm } = await import(`data:text/javascript;base64,${Buffer.from(outputFiles[0].text).toString("base64")}`);

/** What the window was asked to hear, by the first form of all: ahead of everything in the page, but the window's own blur alone, for an element's passes here as well. */
const heard = new Map();
globalThis.addEventListener = (name, run, first) => { assert.equal(first, name !== "blur"); heard.set(name, [...(heard.get(name) ?? []), run]); };

/** As a setup gives it: a cell for each value; an object that is no list is itself, as in a page, and has no `value`. */
const context = { signal: (value) => (value === null || typeof value !== "object" || Array.isArray(value) ? { value } : value) };
const FIRST = { title: "", year: 2027, lent: false, tags: ["new"] };
const rules = (book, issues) => {
  if (book.title.trim() === "") issues.wrong("title", "A book has a title.");
  if (book.year > 2100) issues.wrong("year", "That is a while from now.");
  if (book.lent && !book.tags.length) issues.whole("A book that is lent has a tag.");
};
/** Who takes the form, and when it answers. */
function taker() {
  const it = { calls: 0, last: null, fails: null, open: () => {} };
  it.take = (book) => {
    it.calls += 1;
    it.last = book;
    const { fails } = it;
    return new Promise((done, failed) => (it.open = () => (fails ? failed(fails) : done(`kept ${book.title}`))));
  };
  return it;
}
const made = (it, over = null) => useForm(context, { first: FIRST, rules, send: it.take }, over);

test("an app's own `send` is handed the values alone: a second parameter keeps what it is when nobody says it", async () => {
  const saving = useForm(context, { first: FIRST, send: async (book, preview = false) => `${book.year} ${preview}` });
  await saving.send();
  assert.equal(saving.result, "2027 false");
});

test("fields have the first values and change through their models; the app's own stay", () => {
  const adding = made(taker());
  const title = adding.field("title");
  assert.deepEqual([title.name, title.model.value, adding.model("year").value, adding.dirty], ["title", "", 2027, false]);
  title.model.value = "";
  assert.equal(adding.dirty, false);
  title.model.value = "Emma";
  adding.model("tags").value = ["old"];
  assert.deepEqual([adding.values, adding.dirty, title.model.peek()], [{ title: "Emma", year: 2027, lent: false, tags: ["old"] }, true, "Emma"]);
  assert.deepEqual(FIRST, { title: "", year: 2027, lent: false, tags: ["new"] });
});

test("a rule's word is shown once the field was left or sending was tried", async () => {
  const it = taker();
  const adding = made(it);
  assert.deepEqual([adding.issue("title"), adding.shown("title"), adding.field("title")["aria-invalid"], adding.valid], ["A book has a title.", null, false, false]);
  adding.field("title").onBlur();
  assert.deepEqual([adding.touched("title"), adding.shown("title"), adding.field("title")["aria-invalid"]], [true, "A book has a title.", true]);
  adding.model("year").value = 3000;
  assert.deepEqual([adding.issue("year"), adding.shown("year")], ["That is a while from now.", null]);
  adding.model("lent").value = true;
  adding.model("tags").value = [];
  assert.equal(adding.error, null);
  await adding.send();
  assert.deepEqual([it.calls, adding.tried, adding.pending, adding.shown("year"), adding.error.message], [0, true, false, "That is a while from now.", "A book that is lent has a tag."]);
});

test("it is sent once while one is under way, and has the answer", async () => {
  const it = taker();
  const adding = made(it);
  adding.model("title").value = "Emma";
  let prevented = 0;
  const first = adding.form.onSubmit({ preventDefault: () => (prevented += 1) });
  await adding.send();
  assert.deepEqual([prevented, it.calls, adding.pending, adding.result], [1, 1, true, undefined]);
  it.open();
  await first;
  assert.deepEqual([it.calls, adding.pending, adding.result, it.last.title, adding.error], [1, false, "kept Emma", "Emma", null]);
});

test("it says when an answer is here, until it is sent anew or begun again, and not by typing", async () => {
  const it = taker();
  const adding = made(it);
  adding.model("title").value = "Emma";
  const sent = adding.send();
  assert.equal(adding.done, false);
  it.open();
  await sent;
  assert.equal(adding.done, true);
  adding.model("title").value = "Persuasion";
  assert.equal(adding.done, true);
  it.fails = new Error("No network.");
  const again = adding.send();
  assert.equal(adding.done, false);
  it.open();
  await again;
  assert.equal(adding.done, false);
  it.fails = null;
  const third = adding.send();
  it.open();
  await third;
  assert.equal(adding.done, true);
  adding.model("title").value = " ";
  await adding.send();
  assert.deepEqual([it.calls, adding.done, adding.shown("title")], [3, false, "A book has a title."]);
  adding.model("title").value = "Emma";
  const fourth = adding.send();
  it.open();
  await fourth;
  assert.equal(adding.done, true);
  adding.reset();
  assert.equal(adding.done, false);
});

test("it never rejects, and is as at first after a reset", async () => {
  const it = taker();
  const adding = made(it);
  adding.model("title").value = "Emma";
  adding.field("title").onBlur();
  it.fails = new Error("No network.");
  const sent = adding.send();
  it.open();
  await sent;
  assert.deepEqual([adding.error.message, adding.pending, adding.result], ["No network.", false, undefined]);
  adding.reset();
  assert.deepEqual([adding.values.title, adding.dirty, adding.tried, adding.touched("title"), adding.error], ["", false, false, false, null]);
  adding.model("title").value = "Late";
  it.fails = null;
  const late = adding.send();
  adding.reset();
  assert.equal(adding.pending, false);
  it.open();
  await late;
  assert.deepEqual([adding.result, adding.pending, adding.error], [undefined, false, null]);
  adding.reset({ ...FIRST, title: "Persuasion" });
  assert.deepEqual([adding.values.title, adding.valid], ["Persuasion", true]);
});

test("without first values it has no fields, and takes an input that is checked as well", async () => {
  const it = taker();
  const bare = useForm(context, { rules, send: it.take });
  assert.throws(() => bare.field("title"), /no `first` values/);
  // (Sending never throws: without fields and without an input nothing is sent, as a button alone does, and who takes it says whether that will do.)
  it.fails = new Error("A book, please.");
  const alone = bare.form.onSubmit({ preventDefault() {} });
  it.open();
  it.fails = null;
  await alone;
  assert.deepEqual([it.calls, it.last, bare.pending, bare.error.message], [1, undefined, false, "A book, please."]);
  it.calls = 0;
  await bare.send({ title: " ", year: 1, lent: false, tags: [] });
  assert.deepEqual([it.calls, bare.issue("title")], [0, "A book has a title."]);
  const sent = bare.send({ title: "Emma", year: 1, lent: false, tags: [] });
  it.open();
  await sent;
  assert.deepEqual([it.calls, bare.issue("title"), bare.result], [1, null, "kept Emma"]);
});

test("over something of its own it has the address, and the issues of whoever took it until the field is changed", async () => {
  class Refused extends Error {}
  const issuesOf = (e) => (e instanceof Refused ? e.issues : null);
  const it = taker();
  const adding = made(it, { action: "/rpc/books/add", issuesOf, issues: null, error: null, texts: null });
  assert.deepEqual([adding.form.action, adding.form.method, adding.tried], ["/rpc/books/add", "post", false]);
  assert.deepEqual(Object.keys(made(taker()).form), ["onSubmit"]);
  adding.model("title").value = "Kindred";
  it.fails = Object.assign(new Refused(), { issues: [{ field: "title", says: "We have this one already." }, { field: "", says: "Nothing was kept." }] });
  const sent = adding.send();
  it.open();
  await sent;
  assert.deepEqual([adding.shown("title"), adding.error.message, adding.valid], ["We have this one already.", "Nothing was kept.", true]);
  adding.model("year").value = 1979;
  assert.equal(adding.issue("title"), "We have this one already.");
  adding.model("title").value = "Kindred, again";
  assert.equal(adding.issue("title"), null);
  const begun = made(taker(), { action: "/a", issuesOf, issues: [{ field: "year", says: "it should be a number" }], error: "Not now.", texts: [{ field: "year", text: "18x5", says: "" }] });
  assert.deepEqual([begun.tried, begun.shown("year"), begun.error.message, begun.shown("title")], [true, "it should be a number", "Not now.", "A book has a title."]);
  assert.deepEqual([begun.text("year"), begun.text("title")], ["18x5", null]);
  begun.model("year").value = 1815;
  assert.deepEqual([begun.text("year"), begun.shown("year")], [null, null]);
});

test("a field that holds no value of its type says so, keeps the text, and nothing is sent", async () => {
  const it = taker();
  const adding = made(it);
  adding.model("title").value = "Emma";
  const year = adding.field("year").model;
  year.unread("18x5", "it should be a number");
  assert.deepEqual([adding.valid, adding.issue("year"), adding.shown("year"), adding.text("year")], [false, "it should be a number", null, "18x5"]);
  await adding.send();
  assert.deepEqual([it.calls, adding.pending, adding.shown("year")], [0, false, "it should be a number"]);
  year.unread(null);
  assert.deepEqual([adding.valid, adding.issue("year"), adding.text("year")], [true, null, null]);
  year.unread("x");
  assert.equal(adding.issue("year"), "it isn't what this field takes");
  year.value = 2027;
  assert.deepEqual([adding.valid, adding.dirty], [true, true]);
  year.unread("y");
  adding.reset();
  assert.equal(adding.text("year"), null);
});

/** What a browser does. */
const fire = (name, event = { button: 0 }) => { for (const run of heard.get(name) ?? []) run(event); };
const nextTask = () => new Promise((done) => setTimeout(done));

test("a field that a press leaves speaks when the press is over, and one left by the keyboard at once", async () => {
  const it = taker();
  const adding = made(it);
  // By the keyboard: no press is under way.
  adding.field("title").onBlur();
  assert.equal(adding.shown("title"), "A book has a title.");
  adding.reset();
  // A mouse: the press moves the focus, then it is released on the button, and the click is handed out before anything moves.
  fire("pointerdown");
  fire("mousedown");
  adding.field("title").onBlur();
  assert.deepEqual([adding.touched("title"), adding.shown("title")], [false, null]);
  fire("pointerup");
  fire("mouseup");
  assert.equal(adding.shown("title"), null);
  fire("click");
  assert.equal(adding.shown("title"), null);
  await nextTask();
  assert.deepEqual([adding.touched("title"), adding.shown("title")], [true, "A book has a title."]);
  adding.reset();
  // A finger's tap: it is over as a pointer, and a task later the mouse's events move the focus.
  fire("pointerdown");
  fire("pointerup");
  await nextTask();
  fire("mousedown");
  adding.field("title").onBlur();
  assert.equal(adding.shown("title"), null);
  fire("mouseup");
  fire("click");
  assert.equal(adding.shown("title"), null);
  await nextTask();
  assert.equal(adding.shown("title"), "A book has a title.");
  adding.reset();
  // A press that the system took away is over at once; and what a reset form was left with before doesn't count.
  fire("pointerdown");
  adding.field("title").onBlur();
  fire("pointercancel");
  assert.equal(adding.touched("title"), true);
  fire("pointerdown");
  adding.field("year").onBlur();
  adding.reset();
  fire("pointerup");
  await nextTask();
  assert.deepEqual([adding.touched("year"), adding.touched("title")], [false, false]);
  // The next press doesn't wait for the one before.
  fire("pointerdown");
  adding.field("title").onBlur();
  fire("pointerdown");
  assert.equal(adding.touched("title"), true);
  fire("pointercancel");
  adding.reset();
  // A press whose release is never heard ends with the next key, and when the window loses the focus: the keyboard's way stays at once.
  for (const end of ["keydown", "blur"]) {
    fire("pointerdown");
    fire(end);
    adding.field("title").onBlur();
    assert.equal(adding.touched("title"), true, end);
    adding.reset();
  }
  // Another button than the main one is no press: its release may never come.
  fire("pointerdown", { button: 2 });
  fire("mousedown", { button: 2 });
  adding.field("title").onBlur();
  assert.equal(adding.touched("title"), true);
  // A release with no press under way asks for nothing.
  const timers = globalThis.setTimeout;
  let asked = 0;
  globalThis.setTimeout = (...all) => { asked += 1; return timers(...all); };
  for (const name of ["pointerup", "mouseup", "click"]) fire(name);
  globalThis.setTimeout = timers;
  assert.equal(asked, 0);
});

test("a field that somebody was at before the script came says what is wrong, and nothing else changes", () => {
  const adding = made(taker());
  const title = adding.field("title").model;
  title.wasAt();
  title.wasAt();
  assert.deepEqual([adding.touched("title"), adding.shown("title"), adding.dirty, adding.tried, adding.touched("year")], [true, "A book has a title.", false, false, false]);
});
