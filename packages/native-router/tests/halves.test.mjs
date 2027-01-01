// velvet/native/router's tests: the two halves of src/web/way.mjs when what they tell each other is on its way, as between a page and a worker. A step
// of the browser's that crosses a place which the program writes can't be made in one page by real steps, so a stand-in of the browser's list is
// here, and the messages are handed over by hand. (In a browser: scripts/web/native-router-way.test.velt.)
import assert from "node:assert/strict";
import { test } from "node:test";

/** A browser's list, location and the one listener, as far as way.mjs uses them; and the halves with their mail. */
function both() {
  const list = [{ state: null, url: "/" }];
  let [now, pop] = [0, () => {}];
  const show = () => {
    const { hash, pathname, search } = new URL(list[now].url, "http://page");
    Object.assign(globalThis.location, { hash, pathname, search });
    globalThis.history.state = list[now].state;
  };
  const write = (state, url, push) => {
    if (push) list.splice(++now, list.length, { state, url: url ?? list[now - 1].url });
    else list[now] = { state, url: url ?? list[now].url };
    show();
  };
  globalThis.location = {};
  globalThis.history = { state: null, replaceState: (state, _, url) => write(state, url, false), pushState: (state, _, url) => write(state, url, true) };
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
      step(by) {
        now += by;
        show();
        pop();
      },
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
  // Told once, as a new place: its router asks where that is, and hears of nothing older.
  assert.equal(await program.way_came(), "1");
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
