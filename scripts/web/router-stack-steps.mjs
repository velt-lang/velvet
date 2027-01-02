// web: the small app of velvet/native/router's tests in a browser (app-test.mjs; built by scripts/web/router-page.sh): the pages that stay alive
// under the one that is seen, across the browser's own back and forward, a page that is loaded again, one that isn't saved, and places that the
// browser refuses. Each page counts what is pressed in it: one that was made anew begins at 0.
import { until } from "./browser.mjs";
import { linesOf } from "./heard-lines.mjs";

const LIMIT = Number(process.env.LIMIT ?? 30) * 1000;
/** The middle of the links "Home", "Book seven" and "Book nine", and of the page's count, in points. */
const [X, HOME, SEVEN, NINE, COUNT] = [60, 40, 80, 120, 160];

export default async function kept(hand) {
  const { tab } = hand;
  const hash = () => tab.evaluate("location.hash");
  const places = () => tab.evaluate("history.length");
  const is = (what, ask, want) => until(`${what}: ${want}`, async () => (await ask()) === want, LIMIT);
  /** What a screen reader has of the pages: of the one that is seen, and of none under it. (With a word for the focus, which is where it was.) */
  const pages = async () => {
    const lines = linesOf((await tab.send("Accessibility.getFullAXTree")).nodes).map((line) => line.trim());
    return lines.filter((line) => /^(heading|button) /.test(line)).map((line) => line.replace(" focused", "")).join(", ");
  };
  const shows = (name, count) => is("the page", pages, `button "Count ${count}", heading "${name}" level 2`);
  const count = async (from, to) => {
    for (let n = from + 1; n <= to; n++) {
      await hand.press(X, COUNT);
      await until(`a count of ${n}`, async () => (await pages()).startsWith(`button "Count ${n}"`), LIMIT);
    }
  };
  const go = (by) => tab.evaluate(`history.go(${by})`);

  await tab.send("Emulation.setDeviceMetricsOverride", { width: 560, height: 340, deviceScaleFactor: 1, mobile: false });
  await hand.open();
  await hand.started();
  await shows("At home", 0);
  await count(0, 1);
  await hand.press(X, SEVEN);
  await shows("Book 7", 0);
  await count(0, 2);
  await hand.press(X, NINE);
  await shows("Book 9", 0);
  await count(0, 1);

  await go(-1);
  await shows("Book 7", 2);
  await go(-1);
  await shows("At home", 1);
  hand.check("the browser's back leads to the pages as they were left", true);
  await go(2);
  await shows("Book 9", 0);
  hand.check("its forward makes a page anew: what one came back from had ended", (await hash()) === "#/books/9");
  await go(-2);
  await shows("At home", 1);
  hand.check("two steps in one: the lowest page was still there", true);
  await go(1);
  await shows("Book 7", 0);

  await count(0, 3);
  await go(-1);
  // (The browser has gone and is sent back: the page says no only then.)
  await is("the browser is sent back to what isn't saved", () => tab.evaluate("history.state.velvet + location.hash"), "1#/books/7");
  await shows("Book 7", 3);
  await hand.press(X, NINE);
  await shows("Book 9", 0);
  await go(-1);
  await shows("Book 7", 3);
  hand.check("what isn't saved stays under another page, and is left by nobody", true);

  await hand.press(X, NINE);
  await shows("Book 9", 0);
  await count(0, 1);
  await tab.send("Page.reload");
  await hand.started();
  await shows("Book 9", 0);
  await go(-1);
  await shows("Book 7", 0);
  await count(0, 1);
  await hand.press(X, NINE);
  await shows("Book 9", 0);
  await go(-1);
  await shows("Book 7", 1);
  hand.check("loaded again no page is kept, and from then on they are, by the same places", true);

  // The browser's own limit: it takes no more changes of the address for a while.
  const before = await places();
  const dropped = await tab.evaluate(`(() => { const was = history.state;
    for (let i = 0; i < 400; i++) try { history.replaceState({ ...was, tried: i }, ""); } catch { break; }
    return history.state.tried !== 399; })()`);
  hand.check("the browser refuses changes of its address by now", dropped);
  await hand.press(X, NINE);
  await shows("Book 9", 0);
  await hand.press(X, HOME);
  await shows("At home", 0);
  hand.check("the app goes on where the browser doesn't", (await hash()) === "#/books/7");
  await count(0, 2);
  await is("the address, once the browser takes it", hash, "#/");
  hand.check(`two places that were refused are one: ${before} and then ${await places()}`, (await places()) === before);
  await hand.press(X, SEVEN);
  await shows("Book 7", 0);
  await go(-1);
  await shows("At home", 2);
  await go(-1);
  await shows("Book 7", 1);
  hand.check("and the pages on both sides of it are as they were left", (await hash()) === "#/books/7");
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
