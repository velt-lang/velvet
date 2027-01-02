// velvet/rpc, a page's half: node --test (scripts/quick.sh rpc). The answers are those that server.test.velt has the real server write. $COMMON_NODE: the folder with esbuild.

import assert from "node:assert/strict";
import { createRequire } from "node:module";
import { test } from "node:test";
import { fileURLToPath } from "node:url";

const { buildSync } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const entry = fileURLToPath(new URL("../browser/lib.ts", import.meta.url));
// (`velvet/core` is the page's half of the framework, whose `refreshLoads` the page's own tests try: here it says what it was given.)
const alias = {
  "velvet/core/wire": fileURLToPath(new URL("../../core/browser/wire.ts", import.meta.url)),
  "velvet/core": fileURLToPath(new URL("./refreshed.mjs", import.meta.url)),
  "velvet/use": fileURLToPath(new URL("../../use/browser/lib.ts", import.meta.url)),
};
const { outputFiles } = buildSync({ entryPoints: [entry], bundle: true, alias, write: false, format: "esm", target: "es2022" });
const { serverFn, serverForm, ServerFnError, InputError, OutOfDate, Unreachable, useForm } = await import(
  `data:text/javascript;base64,${Buffer.from(outputFiles[0].text).toString("base64")}`
);

let sent = null;
/** What the server answers from here on; with `signed` false it is somebody else who does. */
function answers(status, text, signed = true) {
  globalThis.fetch = async (url, init) => {
    sent = { url, ...init };
    return new Response(text, { status, headers: signed ? { "x-velvet-rpc": "1" } : {} });
  };
}
const fails = async (call, kind, more) => {
  await assert.rejects(call, (e) => {
    assert.equal(e.constructor, kind);
    for (const [name, value] of Object.entries(more)) assert.deepEqual(e[name], value);
    return true;
  });
};

/** Where the page stands, unless a test says another place. */
const HERE = { pathname: "/", search: "" };
globalThis.location = HERE;

const add = serverForm("books/add");
const all = serverFn("books/all");

test("a line has its name, and a form its address", () => {
  assert.deepEqual([add.route, add.action], [{ name: "books/add", form: true }, "/rpc/books/add"]);
  assert.deepEqual([all.route, all.action], [{ name: "books/all", form: false }, undefined]);
});

test("a call goes to where the page came from, as no other site could send it", async () => {
  answers(200, '{"v":[{"id":1,"at":"1970-01-01T00:00:00.000Z"}],"s":[["a",["o","at","d"]]]}');
  const [book] = await all();
  assert.deepEqual(book, { id: 1, at: new Date(0) });
  assert.deepEqual([sent.url, sent.method, sent.body], ["/rpc/books/all", "POST", "{}"]);
  assert.deepEqual([sent.credentials, sent.redirect], ["same-origin", "manual"]);
  assert.deepEqual(sent.headers, { "content-type": "application/json", "x-velvet-rpc": "" });
  answers(200, "{}");
  assert.equal(await add({ title: "Emma", at: new Date(0) }), undefined);
  assert.equal(sent.body, '{"v":{"title":"Emma","at":"1970-01-01T00:00:00.000Z"}}');
  answers(204, null);
  assert.equal(await add({ title: "Emma" }), undefined);
});

test("says which version of the app it is, when the server's page said so", async () => {
  globalThis.__ui = { version: "3" };
  answers(200, "{}");
  await all();
  assert.equal(sent.headers["x-velvet-rpc"], "3");
  delete globalThis.__ui;
});

test("what the function named is asked for anew before the caller goes on", async () => {
  globalThis.refreshed = [];
  answers(200, '{"v":{"id":2},"k":["books","[\\"book\\",2]"]}');
  const call = add({});
  assert.deepEqual(globalThis.refreshed, []);
  assert.deepEqual(await call, { id: 2 });
  assert.deepEqual(globalThis.refreshed, [["books", '["book",2]']]);
  answers(200, '{"k":["books"]}');
  assert.equal(await add({}), undefined);
  assert.equal(globalThis.refreshed.length, 2);
});

// (The same two answers, and the same rule, as network.test.velt has for a program: a server of another day may still write a key as a list.)
test("of the keys only texts are taken, and only out of a list", async () => {
  globalThis.refreshed = [];
  answers(200, '{"v":1,"k":["books",["book",2],null,7]}');
  await all();
  assert.deepEqual(globalThis.refreshed, [["books"]]);
  answers(200, '{"v":1,"k":"books"}');
  await all();
  assert.equal(globalThis.refreshed.length, 1);
});

test("nothing is asked for anew without keys, after an error, or for a value's own field of that name", async () => {
  globalThis.refreshed = [];
  for (const text of ["{}", '{"v":"books"}', '{"v":{"k":["books"]}}', '{"v":"\\"k\\":[1]"}']) {
    answers(200, text);
    await all();
  }
  answers(409, '{"e":{"kind":"","says":"No.","code":"","issues":[]},"k":["books"]}');
  await assert.rejects(all());
  answers(200, '{"v":1,"k":["books"]}', false);
  await assert.rejects(all());
  assert.deepEqual(globalThis.refreshed, []);
});

test("an error is the one that the server threw", async () => {
  const error = (kind, says, code = "", issues = "[]") => `{"e":{"kind":"${kind}","says":"${says}","code":"${code}","issues":${issues}}}`;
  answers(409, error("", "We have this one already.", "taken"));
  await fails(add({}), ServerFnError, { status: 409, code: "taken", message: "We have this one already." });
  answers(400, error("input", "Something in it isn't right.", "", '[{"field":"title","says":"A book has a title."}]'));
  await fails(add({}), InputError, { status: 400, issues: [{ field: "title", says: "A book has a title." }] });
  answers(409, error("old", "This version is too old for the server."));
  await fails(add({}), OutOfDate, { status: 409 });
  // (A code of the app's own is never taken for one of ours.)
  answers(409, error("", "No.", "old"));
  await fails(add({}), ServerFnError, { code: "old" });
});

const strange = async (status, text, signed) => {
  answers(status, text, signed);
  await fails(all(), Unreachable, { message: `Something else than the app's server answered, with status ${status}.` });
};

test("what something else answers is no answer of the app's, whatever it says", async () => {
  const error = '{"e":{"kind":"","says":"x","code":"","issues":[]}}';
  for (const [status, text] of [[200, "<html>"], [200, '{"message":"down"}'], [200, "{}"], [200, '{"v":1}'], [204, null], [500, error], [502, "Bad Gateway"]]) {
    await strange(status, text, false);
  }
});

test("an answer that is broken is none, and an error is one only with an error's status", async () => {
  for (const [status, text] of [[200, ""], [200, '{"v":'], [200, "[1]"], [500, '{"error":"x"}'], [500, '{"e":"boom"}'], [400, '{"e":{"kind":"input"}}'], [404, "{"]]) {
    await strange(status, text, true);
  }
  await strange(307, '{"e":{"kind":"","says":"x","code":"","issues":[]}}', true);
});

test("no network is unreachable, and whoever gave up has their own word", async () => {
  globalThis.fetch = async () => {
    throw new TypeError("Failed to fetch");
  };
  await fails(all(), Unreachable, { message: "The server can't be reached." });
  const stop = new AbortController();
  globalThis.fetch = async (_, { signal }) => {
    stop.abort(new Error("another key"));
    signal.throwIfAborted();
  };
  await assert.rejects(all(undefined, { signal: stop.signal }), /another key/);
});

test("what can't be written isn't sent", async () => {
  sent = null;
  answers(200, "{}");
  await assert.rejects(add({ year: NaN }), /`year`: NaN can't be written/);
  assert.equal(sent, null);
});

/** As a setup gives it: a cell for each value; an object that is no list is itself, as in a page, and has no `value`. */
const context = { own: { active: true }, signal: (value) => (value === null || typeof value !== "object" || Array.isArray(value) ? { value } : value) };
const input = (kind, issues) => `{"e":{"kind":"${kind}","says":"x","code":"","issues":${JSON.stringify(issues)}}}`;

const FIRST = { title: "", year: 2027 };

test("a form is the form of velvet/use over the line: its address, its fields, and after sending the answer", async () => {
  const adding = useForm(context, add, { first: FIRST });
  assert.deepEqual([adding.form.action, adding.form.method], ["/rpc/books/add?from=%2F", "post"]);
  const title = adding.field("title");
  assert.deepEqual([title.name, title.model.value, title["aria-invalid"], adding.model("year").value], ["title", "", false, 2027]);
  assert.deepEqual([adding.tried, adding.error, adding.pending, adding.result], [false, null, false, undefined]);
  title.model.value = "Emma";
  answers(200, '{"v":{"id":7,"title":"Emma"}}');
  await adding.send();
  assert.equal(sent.body, '{"v":{"title":"Emma","year":2027}}');
  assert.deepEqual([adding.result, adding.error, adding.pending], [{ id: 7, title: "Emma" }, null, false]);
});

test("a form says what the server found wrong beside its field and of the whole, and never rejects", async () => {
  const adding = useForm(context, add, { first: FIRST });
  answers(400, input("input", [{ field: "title", says: "A book has a title." }]));
  await adding.send();
  assert.deepEqual([adding.shown("title"), adding.shown("year"), adding.error], ["A book has a title.", null, null]);
  assert.equal(adding.field("title")["aria-invalid"], true);
  answers(400, input("input", [{ field: "", says: "Nothing of it was kept." }]));
  await adding.send();
  assert.deepEqual([adding.shown("title"), adding.error.message], [null, "Nothing of it was kept."]);
  answers(409, '{"e":{"kind":"","says":"We have this one already.","code":"taken","issues":[]}}');
  await adding.send();
  assert.deepEqual([adding.error.constructor, adding.error.code, adding.pending], [ServerFnError, "taken", false]);
  globalThis.fetch = async () => {
    throw new TypeError("Failed to fetch");
  };
  await adding.send();
  assert.equal(adding.error.constructor, Unreachable);
});

test("a form sends nothing that its rules find wrong, and once while one is under way", async () => {
  let [calls, open] = [0, () => {}];
  globalThis.fetch = async () => {
    calls += 1;
    await new Promise((done) => (open = done));
    return new Response('{"v":1}', { headers: { "x-velvet-rpc": "1" } });
  };
  const rules = (book, issues) => book.title === "" && issues.wrong("title", "Said by the page.");
  const adding = useForm(context, add, { first: FIRST, rules });
  await adding.send();
  assert.deepEqual([calls, adding.shown("title")], [0, "Said by the page."]);
  adding.model("title").value = "Emma";
  const first = adding.send();
  await adding.send();
  assert.deepEqual([calls, adding.pending, adding.result], [1, true, undefined]);
  open();
  await first;
  assert.deepEqual([calls, adding.pending, adding.result], [1, false, 1]);
});

test("a form that is a button alone takes nothing", async () => {
  const leaving = useForm(context, add);
  answers(200, "{}");
  await leaving.send();
  assert.deepEqual([sent.body, leaving.error, leaving.pending], ["{}", null, false]);
});

test("a form begins with what the server found wrong when a browser had sent it by itself, and takes that once", () => {
  const fault = { issues: [{ field: "year", says: "it should be a number" }], error: "Not now.", fields: [["title", ["Emma"]], ["year", ["18x5"]], ["lent", []], ["tags", ["old", "dear"]], ["other", ["never"]]] };
  globalThis.__ui = { carried: { "velvet/rpc form books/add": JSON.stringify(fault), "velvet/rpc form other": "{" } };
  const first = { title: "", year: 2027, lent: true, tags: [], secret: "" };
  const adding = useForm(context, add, { first });
  assert.deepEqual(adding.values, { title: "Emma", year: 2027, lent: false, tags: ["old", "dear"], secret: "" });
  assert.deepEqual([adding.tried, adding.shown("year"), adding.text("year"), adding.text("title"), adding.error.message], [true, "it should be a number", "18x5", null, "Not now."]);
  assert.deepEqual(Object.keys(globalThis.__ui.carried), ["velvet/rpc form other"]);
  // One that is made anew begins as new; what can't be read is nothing.
  const again = useForm(context, add, { first });
  assert.deepEqual([again.values.title, again.tried, again.error], ["", false, null]);
  assert.equal(useForm(context, serverForm("other"), { first }).tried, false);
  // A number that is one is the value, and no text beside it.
  globalThis.__ui = { carried: { "velvet/rpc form books/add": JSON.stringify({ ...fault, issues: [], fields: [["year", [" 1815 "]]] }) } };
  const right = useForm(context, add, { first });
  assert.deepEqual([right.values.year, right.text("year"), right.values.title], [1815, null, ""]);
  delete globalThis.__ui;
});

test("a form goes where its function leads when that is another page of this site, in place of this one; the same page stays", async () => {
  const went = [];
  globalThis.location = { pathname: "/sign-in", search: "?from=shelf", replace: (to) => went.push(to) };
  const signing = useForm(context, serverForm("people/sign-in"), { first: { name: "ann" } });
  answers(200, '{"n":"/"}');
  await signing.send();
  assert.deepEqual([went, signing.done, signing.error], [["/"], true, null]);
  answers(200, '{"v":7,"k":["books"],"n":"/books?page=2#top"}');
  globalThis.refreshed = [];
  await signing.send();
  assert.deepEqual([went, globalThis.refreshed, signing.result], [["/", "/books?page=2#top"], [["books"]], 7]);
  // The page it stands on: nothing goes, and what is another now was asked anew.
  answers(200, '{"k":["books"],"n":"/sign-in?from=shelf"}');
  await signing.send();
  assert.equal(went.length, 2);
  assert.equal(globalThis.refreshed.length, 2);
  // Nothing said: nothing goes.
  answers(200, "{}");
  await signing.send();
  assert.equal(went.length, 2);
  globalThis.location = HERE;
});

test("a form with `onNext` hands on where its function leads, and the page stays; what is no path of this site is handed to nobody", async () => {
  const went = [], heard = [];
  globalThis.location = { pathname: "/order", search: "", replace: (to) => went.push(to) };
  const ordering = useForm(context, serverForm("shop/order"), { first: { name: "ann" }, onNext: (path) => heard.push([path, ordering.pending]) });
  answers(200, '{"v":7,"n":"/thanks/7"}');
  await ordering.send();
  assert.deepEqual([went, heard, ordering.result, ordering.pending], [[], [["/thanks/7", true]], 7, false]);
  for (const out of ["//evil.example", "https://evil.example/", "javascript:alert(1)", ["/"], "/order"]) {
    answers(200, JSON.stringify({ v: 8, n: out }));
    await ordering.send();
    assert.deepEqual([went, heard.length, ordering.result], [[], out === "/order" ? 2 : 1, 8], JSON.stringify(out));
  }
  answers(409, '{"e":{"kind":"","says":"No.","code":"","issues":[]},"n":"/thanks/7"}');
  await ordering.send();
  assert.deepEqual([went, heard.length, ordering.error.message], [[], 2, "No."]);
  globalThis.location = HERE;
});

/** Two sendings under way at once, the form begun again between them: the later is answered first. What was gone to, and the form's result. */
async function begunAgain(more, own = { active: true }) {
  const went = [], open = [];
  globalThis.location = { pathname: "/order", search: "", replace: (to) => went.push(to) };
  globalThis.fetch = () => new Promise((done) => open.push((n) => done(new Response(`{"v":"${n}","n":"/${n}"}`, { status: 200, headers: { "x-velvet-rpc": "1" } }))));
  const form = useForm({ ...context, own }, serverForm("shop/order"), { first: { name: "ann" }, ...more(went) });
  const a = form.send();
  form.reset();
  const b = form.send();
  open[1]("b");
  await b;
  open[0]("a");
  await a;
  globalThis.location = HERE;
  return [went, form.result];
}

test("an answer to a form that was begun again leads nowhere, by `onNext` or by a new document", async () => {
  assert.deepEqual(await begunAgain(() => ({})), [["/b"], "b"]);
  assert.deepEqual(await begunAgain((went) => ({ onNext: (to) => went.push(`by ${to}`) })), [["by /b"], "b"]);
});

test("`onNext` of a form that is gone with its component isn't called; a new document still comes", async () => {
  assert.deepEqual(await begunAgain((went) => ({ onNext: (to) => went.push(`by ${to}`) }), { active: false }), [[], "b"]);
  assert.deepEqual(await begunAgain(() => ({}), { active: false }), [["/b"], "b"]);
});

test("a form goes nowhere that is no path of this site, whatever the answer says", async () => {
  const went = [];
  globalThis.location = { pathname: "/sign-in", search: "", replace: (to) => went.push(to) };
  const signing = useForm(context, serverForm("people/sign-in"), { first: { name: "ann" } });
  for (const out of ["//evil.example", "https://evil.example/", "/\\evil.example", "/%2f%2fevil.example", "/%5Cevil.example", "/\t/evil.example", "javascript:alert(1)", "/a\r\nb", "/books/../list", "/books/..", "/./list?a=/", "/books/%2E%2e/list", "/books%2f..%2Flist", "/a\\b", "/a%5cb", "/a%0ab", "/a b", "evil", "", 7, null, ["/"], { to: "/" }]) {
    answers(200, JSON.stringify({ n: out }));
    await signing.send();
    assert.deepEqual([went, signing.done], [[], true], JSON.stringify(out));
  }
  globalThis.location = HERE;
});

test("a form follows each honest path of this site", async () => {
  const went = [];
  globalThis.location = { pathname: "/sign-in", search: "", replace: (to) => went.push(to) };
  const signing = useForm(context, serverForm("people/sign-in"), { first: { name: "ann" } });
  const all = ["/", "/books/7?page=2&next=//x#top", "/a%20b", "/%C3%A5", "/a//b", "/a:b", "/100%25", "/?q=/../x", "/#//x", "/...", "/a..b/.c", "/å€", "/a?x=%zz&y=%5c"];
  for (const to of all) {
    answers(200, JSON.stringify({ n: to }));
    await signing.send();
  }
  assert.deepEqual(went, all);
  globalThis.location = HERE;
});

test("what a form follows is this site's for the browser too, whatever signs are in it", async () => {
  const went = [];
  const home = "https://shop.example";
  globalThis.location = { pathname: "/sign-in", search: "", replace: (to) => went.push(to) };
  const signing = useForm(context, serverForm("people/sign-in"), { first: { name: "ann" } });
  const signs = ["/", "/", "\\", "\t", "\n", "\r", "\0", " ", "\u00a0", "\u2028", "@", ":", ".", "..", "?", "#", "%2f", "%5C", "%09", "evil.example", "é"];
  for (let i = 0; i < 20000; i++) {
    let to = "/";
    for (let n = i; n > 0; n = Math.floor(n / signs.length)) to += signs[n % signs.length];
    answers(200, JSON.stringify({ n: to }));
    await signing.send();
    if (went.length > 0) assert.equal(new URL(went.pop(), home).origin, home, JSON.stringify(to));
  }
  globalThis.location = HERE;
});

test("a call that is no form hears nothing of where anything leads", async () => {
  const went = [];
  globalThis.location = { pathname: "/", search: "", replace: (to) => went.push(to) };
  answers(200, '{"v":1,"n":"/elsewhere"}');
  assert.equal(await all(), 1);
  assert.equal(await add({ title: "Emma" }), 1);
  assert.deepEqual(went, []);
  globalThis.location = HERE;
});

test("a form says in its address on which page it stands, as the server wrote it", () => {
  const actionAt = (pathname, search) => {
    globalThis.location = { pathname, search };
    return useForm(context, add, { first: FIRST }).form.action;
  };
  assert.equal(actionAt("/shelf", "?page=2"), "/rpc/books/add?from=%2Fshelf%3Fpage%3D2");
  assert.equal(actionAt("/", ""), "/rpc/books/add?from=%2F");
  // The page that was written again stands at the function's address, and says there where it stood.
  assert.equal(actionAt("/rpc/books/add", "?from=%2Fshelf%3Fpage%3D2"), "/rpc/books/add?from=%2Fshelf%3Fpage%3D2");
  for (const said of ["", "?from=", "?other=1"]) assert.equal(actionAt("/rpc/books/add", said), "/rpc/books/add", said);
  // What somebody wrote there is one text in the address, whatever it is: the server looks at it, and leads nobody to another site (unscripted.test.velt).
  assert.equal(actionAt("/rpc/books/add", "?from=%2F%2Fevil.example%26a%3D1"), "/rpc/books/add?from=%2F%2Fevil.example%26a%3D1");
  globalThis.location = HERE;
});
