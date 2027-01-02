// velvet/native/router's tests: the two halves of src/web/way.mjs when what they tell each other is on its way, as between a page and a worker. A step
// of the browser's that crosses a place which the program writes can't be made in one page by real steps, so a stand-in of the browser's list is
// here, and the messages are handed over by hand. (In a browser: scripts/web/native-router-way.test.velt.)
import assert from "node:assert/strict";
import { test } from "node:test";

/** A browser's list, location and the one listener, as far as way.mjs uses them; and the halves with their mail. */
function both(refuses = () => "") {
  const list = [{ state: null, url: "/" }];
  let [now, pop] = [0, () => {}];
  /** A step, which a browser tells of a moment after. */
  const moved = (by) => {
    now += by;
    show();
    pop();
  };
  const show = () => {
    const { hash, pathname, search, href } = new URL(list[now].url, "http://page");
    Object.assign(globalThis.location, { hash, pathname, search, href });
    globalThis.history.state = list[now].state;
  };
  const write = (state, url, push) => {
    // "throws": as Safari past its limit; "drops": as Chrome past its own, without a word.
    const refused = refuses();
    if (refused === "throws") throw new DOMException("too many changes of the address", "SecurityError");
    if (refused === "drops") return;
    if (push) list.splice(++now, list.length, { state, url: url ?? list[now - 1].url });
    else list[now] = { state, url: url ?? list[now].url };
    show();
  };
  globalThis.location = {};
  globalThis.history = { state: null, go: (by) => queueMicrotask(() => moved(by)), replaceState: (state, _, url) => write(state, url, false), pushState: (state, _, url) => write(state, url, true) };
  globalThis.addEventListener = (_, run) => void (pop = run);
  const element = { style: {}, addEventListener() {}, append() {}, before() {}, setAttribute() {}, removeAttribute() {}, getAttribute: () => null };
  globalThis.document = { createElement: () => ({ ...element }) };
  show();
  const [toPage, toProgram] = [[], []];
  const [pageEnd, programEnd] = [{ tell: (...all) => toPage.push(all) }, { tell: (...all) => toProgram.push(all) }];
  return import("../src/web/way.mjs").then(({ default: way }) => {
    const start = way.page({ canvas: { ...element } }, programEnd);
    const program = way(null, pageEnd, start);
    return {
      program,
      /** The user's own step. */
      step: moved,
      pageHears: () => toPage.splice(0).forEach(([what, ...all]) => programEnd.told[what](...all)),
      programHears: () => toProgram.splice(0).forEach(([what, ...all]) => pageEnd.told[what](...all)),
    };
  });
}

test("a place written while a step back is on its way gets the number after where the browser is", async () => {
  const { program, step, pageHears, programHears } = await both();
  for (const to of ["#/a", "#/b", "#/c"]) program.way_put(to, false);
  pageHears();
  assert.equal(history.state.velvet, 3);
  step(-1);
  // The program hasn't heard of it, and writes from where it believes it is.
  program.way_put("#/d", false);
  assert.equal(program.way_at(), 4);
  programHears();
  assert.equal(program.way_at(), 4, "the step from before that place is old news");
  pageHears();
  assert.equal(history.state.velvet, 3, "the page counts");
  assert.equal(location.hash, "#/d");
  programHears();
  assert.equal(program.way_at(), 3);
  assert.equal(program.way_address(), "/d");
  // Told once, and only its number: the router is there already, and hears of nothing older.
  assert.equal(await program.way_came(), "2");
  let more = false;
  void program.way_came().then(() => (more = true));
  await new Promise((go) => setTimeout(go));
  assert.equal(more, false);
});

test("a step that is heard in time is told with the places written by then, and another address for a place keeps its number", async () => {
  const { program, step, pageHears, programHears } = await both();
  program.way_put("#/a", false);
  pageHears();
  step(-1);
  programHears();
  assert.equal(await program.way_came(), "0");
  assert.equal(program.way_address(), "");
  assert.equal(program.way_at(), 0);
  program.way_put("#/b", true);
  // (At once, and not only when the page has said where it is.)
  assert.equal(program.way_at(), 0);
  pageHears();
  programHears();
  assert.equal(history.state.velvet, 0);
  assert.equal(program.way_at(), 0);
  assert.equal(program.way_address(), "/b");
});

for (const how of ["throws", "drops"]) {
  test(`letters into the address past what the browser takes (it ${how}): the app keeps them all, and the address is right in the end`, async (t) => {
    t.mock.timers.enable({ apis: ["setTimeout"] });
    let taken = 0;
    const { program, pageHears, programHears } = await both(() => (taken++ < 6 ? "" : how));
    // (One change is the page's own at its start: so five of the program's are taken.)
    let typed = "";
    for (let i = 0; i < 30; i++) {
      typed += "abcdefghijklmnopqrstuvwxyz0123"[i];
      program.way_put(`#/?q=${typed}`, true);
      pageHears();
      programHears();
      // The app is where the person brought it, whatever the browser took.
      assert.equal(program.way_address(), `/?q=${typed}`);
      assert.equal(program.way_at(), 0);
    }
    assert.equal(location.hash, "#/?q=abcde");
    // Still refusing: it is tried again, and stays owed.
    t.mock.timers.tick(1000);
    assert.equal(location.hash, "#/?q=abcde");
    taken = 0;
    t.mock.timers.tick(1000);
    assert.equal(location.hash, `#/?q=${typed}`);
    assert.equal(history.state.velvet, 0);
    programHears();
    assert.equal(program.way_address(), `/?q=${typed}`);
    assert.equal(program.way_at(), 0);
    // Only the number was told, once: nothing is owed any more.
    assert.equal(await program.way_came(), "2");
    taken = 100;
    t.mock.timers.tick(5000);
    assert.equal(location.hash, `#/?q=${typed}`);
  });

  test(`places that the browser refuses (it ${how}) become one place once it takes changes again, and a step comes first`, async (t) => {
    t.mock.timers.enable({ apis: ["setTimeout"] });
    let refused = "";
    const { program, step, pageHears, programHears } = await both(() => refused);
    program.way_put("#/a", false);
    pageHears();
    refused = how;
    program.way_put("#/b", false);
    program.way_put("#/c", false);
    program.way_put("#/d", true);
    pageHears();
    programHears();
    assert.equal(program.way_address(), "/d");
    assert.equal(program.way_at(), 3);
    assert.equal(location.hash, "#/a");
    refused = "";
    t.mock.timers.tick(1000);
    programHears();
    // One new place, with the last address, though that one was another address for a place; the program's number is the page's again.
    assert.equal(location.hash, "#/d");
    assert.equal(history.state.velvet, 2);
    assert.equal(program.way_at(), 2);
    assert.equal(await program.way_came(), "2");

    // Owed again, and the program steps back: the place it leaves was never written, so it ends where the browser is.
    refused = how;
    program.way_put("#/e", false);
    pageHears();
    program.way_go(-1);
    pageHears();
    programHears();
    assert.equal(program.way_address(), "/d");
    assert.equal(program.way_at(), 2);
    assert.equal(await program.way_came(), "0");
    refused = "";
    t.mock.timers.tick(1000);
    assert.equal(location.hash, "#/d");

    // Another address for this place is owed, and the browser's own back comes first: what was owed is dropped, and the step is the browser's.
    refused = how;
    program.way_put("#/f", true);
    pageHears();
    refused = "";
    step(-1);
    programHears();
    t.mock.timers.tick(1000);
    assert.equal(location.hash, "#/a");
    assert.equal(program.way_address(), "/a");
    assert.equal(program.way_at(), 1);

    // A NEW place is owed, and the browser's own back comes first: the person steps from the app's place to the browser's, and no further.
    program.way_put("#/g", false);
    pageHears();
    programHears();
    assert.equal(location.hash, "#/g");
    refused = how;
    program.way_put("#/h", false);
    pageHears();
    assert.equal(program.way_address(), "/h");
    refused = "";
    step(-1);
    assert.equal(location.hash, "#/a");
    programHears();
    assert.equal(program.way_address(), "/h", "not told of the place it was stepped past");
    await new Promise((go) => queueMicrotask(go));
    programHears();
    assert.equal(location.hash, "#/g");
    assert.equal(program.way_address(), "/g");
    assert.equal(program.way_at(), 2);
    t.mock.timers.tick(1000);
    assert.equal(location.hash, "#/g");
  });

  test(`two steps back by the browser while a new place is owed (it ${how}) are the browser's: it stays where it went`, async (t) => {
    t.mock.timers.enable({ apis: ["setTimeout"] });
    let refused = "";
    const { program, step, pageHears, programHears } = await both(() => refused);
    for (const to of ["#/a", "#/b"]) program.way_put(to, false);
    pageHears();
    refused = how;
    program.way_put("#/c", false);
    pageHears();
    refused = "";
    step(-2);
    await new Promise((go) => queueMicrotask(go));
    programHears();
    t.mock.timers.tick(1000);
    assert.equal(location.hash, "");
    assert.equal(program.way_address(), "");
    assert.equal(program.way_at(), 0);
  });

  /** At "#/b" with "#/c" refused, and the browser, which drops steps now too, was taken back to "#/a". */
  const steppedBack = async () => {
    let refused = "";
    const all = await both(() => refused);
    for (const to of ["#/a", "#/b"]) all.program.way_put(to, false);
    all.pageHears();
    refused = how;
    all.program.way_put("#/c", false);
    all.pageHears();
    globalThis.history.go = () => {};
    all.step(-1);
    all.programHears();
    assert.equal(all.program.way_address(), "/c");
    return { ...all, takes: () => void (refused = "") };
  };

  test(`a step back while a new place is owed, and the step that would put it right is dropped (it ${how}): the app goes where the browser is`, async (t) => {
    t.mock.timers.enable({ apis: ["setTimeout"] });
    const { program, programHears } = await steppedBack();
    t.mock.timers.tick(1000);
    programHears();
    assert.equal(location.hash, "#/a");
    assert.equal(program.way_address(), "/a");
    assert.equal(program.way_at(), 1);
    assert.equal(await program.way_came(), "0");
  });

  test(`a place that the app writes while that step is awaited (it ${how}) is where it stays, and an app that ended hears nothing`, async (t) => {
    t.mock.timers.enable({ apis: ["setTimeout"] });
    const { program, pageHears, programHears, takes } = await steppedBack();
    // (Refused as well: it is owed, and nobody takes the app away from it meanwhile.)
    program.way_put("#/d", false);
    pageHears();
    t.mock.timers.tick(1000);
    programHears();
    assert.equal(program.way_address(), "/d");
    takes();
    t.mock.timers.tick(1000);
    programHears();
    assert.equal(location.hash, "#/d");
    assert.equal(program.way_at(), 2);

    const ended = await steppedBack();
    ended.program.way_end();
    ended.pageHears();
    t.mock.timers.tick(3000);
    ended.programHears();
    assert.equal(ended.program.way_address(), "/c");
  });

  test(`an app that ends owes the browser nothing (it ${how})`, async (t) => {
    t.mock.timers.enable({ apis: ["setTimeout"] });
    let refused = "";
    const { program, pageHears, programHears } = await both(() => refused);
    program.way_put("#/a", false);
    pageHears();
    refused = how;
    program.way_put("#/b", false);
    pageHears();
    program.way_end();
    pageHears();
    refused = "";
    t.mock.timers.tick(3000);
    assert.equal(location.hash, "#/a");
    programHears();
    assert.equal(program.way_at(), 2, "and is told nothing");
  });
}
