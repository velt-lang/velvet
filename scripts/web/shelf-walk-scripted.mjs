// web: the walk through apps/shelf once more, with the page's script: what a form does then is done in place, and the same steps end the same way.
// For shelf-walk.mjs, which starts the program and the browser.

import { until } from "./browser.mjs";

const text = (value) => JSON.stringify(value);

export async function scripted(tab, at, check) {
  let loads = 0, posts = 0;
  const documents = [], scripts = [];
  tab.on("Page.loadEventFired", () => { loads += 1; });
  tab.on("Network.requestWillBeSent", ({ request }) => { if (request.method === "POST") posts += 1; });
  tab.on("Network.responseReceived", ({ type, response }) => {
    if (type === "Document") documents.push(response.status);
    if (type === "Script") scripts.push(`${response.status} ${response.mimeType} ${new URL(response.url).pathname}`);
  });
  await tab.send("Page.enable");
  await tab.send("Network.enable");
  /** Does it, and waits for the page that follows. */
  const then = async (act) => { const before = loads; await act(); await until("the next page", () => loads > before, 20000); };
  const go = (path) => then(() => tab.send("Page.navigate", { url: `${at}${path}` }));
  const shown = (selector) => tab.evaluate(`document.querySelector(${text(selector)})?.textContent ?? ""`);
  const count = (selector) => tab.evaluate(`document.querySelectorAll(${text(selector)}).length`);
  const url = () => tab.evaluate("location.href");
  /** Typed as somebody types it: the field hears of it. */
  const fill = async (selector, value) => {
    await tab.evaluate(`(() => { const field = document.querySelector(${text(selector)}); field.focus(); field.select(); document.execCommand("delete"); })()`);
    await tab.send("Input.insertText", { text: value });
  };
  const click = (selector) => tab.evaluate(`document.querySelector(${text(selector)}).click()`);
  /** Waits until the page says it, with a deadline, and gives what it says. */
  const says = (selector, what) => until(`${selector} to say something`, async () => { const said = await shown(selector); return what(said) ? said : null; }, 10000);

  await go("/");
  check("with its script: a stranger is led to signing in, and the script comes", (await url()) === `${at}/sign-in` && scripts.join() === "200 text/javascript /shelf.js");

  await fill("#name", "ann");
  await fill("#password", "not-her-secret");
  const [before, entries] = [documents.length, await tab.evaluate("history.length")];
  await click("#enter");
  const wrong = await says("#sign-in-error", (said) => said !== "");
  check("a wrong password is said in place: no other page", wrong === "The name or the password isn't right." && documents.length === before && (await url()) === `${at}/sign-in`);

  await fill("#password", "anns-secret");
  await then(() => click("#enter"));
  check("the right one leads to the shelf, a new document", (await url()) === `${at}/` && (await shown("#who")) === "ann");
  check("  in place of the page for signing in: going back doesn't lead to it", (await tab.evaluate("history.length")) === entries);

  const hostile = "\"><script>document.title=\"got in\"</script><img src=x onerror=\"document.title=1\">";
  const [pages, sent] = [documents.length, posts];
  await fill("#title", hostile);
  await fill("#year", "2001");
  await click("#add-book");
  await says("#books", (said) => said.includes(hostile));
  check("a book is added in place, and the list is asked anew", documents.length === pages && posts > sent);
  check("  what was typed is a text: no element of it", (await count("#books script, #books img")) === 0 && (await tab.evaluate("document.title")) === "");

  const asked = posts;
  await fill("#title", "   ");
  await fill("#year", "2500");
  await click("#add-book");
  const title = await says("#title-wrong", (said) => said !== "");
  check("a book that is wrong isn't sent: what is wrong stands beside each field", title === "A book has a title." && (await shown("#year-wrong")).trim().startsWith("A year from 1 to 2100.") && posts === asked);

  // The forms of a row are the browser's own also now: the page comes again, and the script takes over what the server said.
  await fill("#books li input[name=to]", "carl");
  await then(() => click("#books li button"));
  check("lending to nobody: the page again with 422, said on it after the script took over", documents.at(-1) === 422 && (await says("#lend-error", (said) => said.trim() !== "")).trim() === "Nobody else here has that name.");
  await go("/");
  await fill("#books li input[name=to]", "ben");
  await then(() => click("#books li button"));
  check("lending to ben: back on the shelf, and it says with whom", (await url()) === `${at}/` && (await shown("#books")).includes("(with ben)"));
  await then(() => click("#books li button"));
  check("taken back", (await url()) === `${at}/` && !(await shown("#books")).includes("(with ben)"));

  await then(() => click("#sign-out button"));
  check("signed out: led to signing in", (await url()) === `${at}/sign-in`);
}
