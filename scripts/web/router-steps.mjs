// web: the small app of velvet/native/router's tests in a browser (app-test.mjs; built by scripts/web/router-page.sh): its links by the mouse, the
// browser's own back and forward, a page that is loaded again at a place, and what of a link is the browser's: a new tab and its menu.
import { until } from "./browser.mjs";

const LIMIT = Number(process.env.LIMIT ?? 30) * 1000;
/** The middle of the links "Home", "Book seven" and "Book nine", of a page's count and a book's link to another, and a place beside them, in points. */
const [X, HOME, SEVEN, NINE, COUNT, OTHER, BESIDE] = [60, 40, 80, 120, 160, 200, 300];

export default async function ways(hand) {
  const { tab } = hand;
  const hash = () => tab.evaluate("location.hash");
  const title = () => tab.evaluate("document.title");
  const href = () => tab.evaluate(`document.querySelector("#app").closest("a")?.getAttribute("href") ?? "none"`);
  const is = (what, ask, want) => until(`${what}: ${want}`, async () => (await ask()) === want, LIMIT);
  const move = (y) => tab.send("Input.dispatchMouseEvent", { type: "mouseMoved", x: X, y });
  /** A click there, and what the browser would do of it by itself: the page's listener says, and lets nothing open. */
  const click = async (y, button, modifiers = 0) => {
    for (const type of ["mousePressed", "mouseReleased"]) {
      await tab.send("Input.dispatchMouseEvent", { type, x: X, y, button, buttons: type === "mousePressed" ? { left: 1, right: 2, middle: 4 }[button] : 0, clickCount: 1, modifiers });
    }
    return await tab.evaluate(`(() => { const all = globalThis.did; globalThis.did = ""; return all; })()`);
  };
  const listen = () => tab.evaluate(`globalThis.did = "";
    for (const name of ["click", "auxclick", "contextmenu"]) document.addEventListener(name, (e) => {
      const to = e.target.closest("a[href]")?.getAttribute("href");
      did += name + (e.defaultPrevented ? " no" : " " + to) + ";"; e.preventDefault(); }); 0`);

  await tab.send("Emulation.setDeviceMetricsOverride", { width: 560, height: 340, deviceScaleFactor: 1, mobile: false });
  await hand.open();
  await hand.started();
  await hand.heard('heading "At home" level 2');
  hand.check("it begins at home, and writes no address for that", (await hash()) === "");
  hand.check("beside a link the canvas is no link", (await href()) === "none");
  hand.check("a screen reader hears the app's links, and none around all of it", !(await hand.heard('link "Home"')).some((line) => line.includes('link "ways"') || line.includes('link "main"')));

  await hand.press(X, SEVEN);
  await hand.heard('heading "Book 7" level 2');
  await is("the address", hash, "#/books/7");
  await is("the tab's title", title, "Book 7");
  hand.check("a click on a link shows its page, and the address says where one is", true);
  await hand.press(X, NINE);
  await hand.heard('heading "Book 9" level 2');
  await is("the title that the page gave itself", title, "The ninth");
  await hand.press(X, SEVEN);
  await is("the tab's title", title, "Book 7");
  await tab.evaluate("history.back()");
  await is("the title of a page that is seen again", title, "The ninth");
  await tab.evaluate("history.back()");
  await hand.heard('heading "Book 7" level 2');
  await is("the tab's title", title, "Book 7");
  await tab.evaluate("history.back()");
  await hand.heard('heading "At home" level 2');
  await is("the tab's title", title, "Home");
  hand.check("the tab has the title of the page that is seen, each time", true);
  await tab.evaluate("history.go(2)");
  await hand.heard('heading "Book 9" level 2');
  hand.check("the browser's back and forward lead through the pages", (await hash()) === "#/books/9");
  await hand.keep("router");

  await tab.send("Page.reload");
  await hand.started();
  await hand.heard('heading "Book 9" level 2');
  await tab.evaluate("history.back()");
  await hand.heard('heading "Book 7" level 2');
  hand.check("loaded again it is at the same page, and back still leads to the one before", true);
  await tab.evaluate(`location.hash = "#/books/12"`);
  await hand.heard('heading "Book 12" level 2');
  await tab.evaluate(`location.hash = "#/nowhere"`);
  await hand.heard('heading "No such page" level 2');
  hand.check("an address that somebody writes is gone to, and one that no page has says so", true);
  // (Where no page is there are no links either: the table's own words stand in the place of all.)
  await tab.evaluate("history.back()");
  await hand.heard('heading "Book 12" level 2');

  await listen();
  await move(SEVEN);
  await is("the link under the pointer", href, "#/books/7");
  const middle = await click(SEVEN, "middle");
  hand.check(`a middle click on a link is the browser's, with the link's address: ${middle}`, middle === "auxclick #/books/7;");
  hand.check("and so is a click with Control", (await click(SEVEN, "left", 2)) === "click #/books/7;");
  await move(HOME);
  await is("the link under the pointer", href, "#/");
  await hand.heard('heading "Book 12" level 2');
  hand.check("neither has changed this page", (await hash()) === "#/books/12");
  hand.check("the menu of the right button there is the browser's too", (await click(HOME, "right")).startsWith("contextmenu #/;"));
  hand.check("a plain click is the app's alone", (await click(HOME, "left")) === "click no;");
  await hand.heard('heading "At home" level 2');
  await move(BESIDE);
  await is("the link under the pointer", href, "none");
  const beside = [await click(BESIDE, "middle"), await click(BESIDE, "right")];
  // (The pointer rests from here on; what lies under it is another each time.)
  await hand.press(X, SEVEN);
  await hand.heard('heading "Book 7" level 2');
  await hand.press(X, COUNT);
  await move(OTHER);
  await is("the link under the pointer", href, "#/books/11");
  for (const type of ["keyDown", "keyUp"]) await tab.send("Input.dispatchKeyEvent", { type, key: " ", code: "Space", text: type === "keyDown" ? " " : undefined });
  await is("the same link, that leads elsewhere now", href, "#/books/12");
  await hand.press(X, OTHER);
  await hand.heard('heading "Book 12" level 2');
  await is("the next page's link in its place", href, "#/books/10");
  await tab.evaluate("history.back()");
  await is("the link of a page that is seen again", href, "#/books/12");
  await tab.evaluate("history.back()");
  await hand.heard('heading "At home" level 2');
  await is("where the page that is seen has none", href, "none");
  hand.check("under a pointer that rests the browser has the link that is there", true);
  hand.check(`beside a link nothing is the browser's: ${beside}`, beside[0] === "auxclick undefined;" && beside[1].startsWith("contextmenu no;"));
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
