// web: apps/gallery in a browser whose driver has less than Chromium's (app-test.mjs): what gallery-steps.mjs does by mouse, keys and wheel, and each page of the kit opened once.
// Left out of it: the browser's own text size, and what a screen reader hears. Firefox on Linux, with its unfinished switch for WebGPU:
//   scripts/web-app.sh apps/gallery
//   FIREFOX_WANTS='{"dom.webgpu.enabled": true}' BROWSER=firefox node scripts/web/app-test.mjs apps/gallery/target/velt/gallery-page scripts/web/gallery-short-steps.mjs [folder for pictures]

/** In points: the heading, what the button "Save" counts, and where the third letter in the first field will be. */
const [TITLE, SAVED, LETTER] = [[250, 30, 500, 40], [604, 612, 120, 28], [300, 208, 20, 16]];
/** The button "Save", the page "Field, Input" in the side bar, the first field on it. */
const [SAVE, FIELDS, NAME] = [[304, 625], [67, 249], [400, 215]];
const PAGES = ["Checkbox, Switch", "RadioGroup, Tabs", "Accordion, Toggles", "Slider, Progress", "Field, Input", "Select, Combobox", "Row, Column", "Calendar, DateField", "Table, TreeView",
  "Card, Badge", "Alert, Avatar", "Menu, Dialog", "Breadcrumbs, Pages"];

export default async function gallery(hand) {
  await hand.tab.send("Emulation.setDeviceMetricsOverride", { width: 1040, height: 720, deviceScaleFactor: 1, mobile: false });
  await hand.open();
  console.log(`first picture after ${await hand.started()} ms`);
  await hand.keep("gallery");

  const never = await hand.seen(...SAVED);
  await hand.press(...SAVE);
  await hand.other(never, ...SAVED);
  hand.check("a press is counted", true);
  const buttons = await hand.seen(...TITLE);
  await hand.press(...FIELDS);
  await hand.other(buttons, ...TITLE);
  hand.check("another page opens", true);
  await hand.press(...NAME);
  const empty = await hand.seen(...LETTER);
  await hand.type("Velvet web");
  await hand.other(empty, ...LETTER);
  hand.check("a field takes what is typed", true);
  await hand.keep("gallery-typed");
  const fields = await hand.seen(...TITLE);
  await hand.wheel(620, 400, 240);
  await hand.other(fields, ...TITLE);
  hand.check("the wheel scrolls the heading away", true);

  // By the elements that the page keeps for screen readers.
  for (const name of PAGES) {
    const was = await hand.seen(...TITLE);
    const there = await hand.tab.evaluate(`(() => { const one = [...document.querySelectorAll("button, [role=button]")].find((b) => (b.getAttribute("aria-label") || b.textContent) === ${JSON.stringify(name)}); one?.click(); return !!one; })()`);
    hand.check(`its page "${name}" opens`, there && (await hand.other(was, ...TITLE)) !== was);
    await hand.keep(`gallery-${name.toLowerCase().replace(/\W+/g, "-")}`);
  }
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
