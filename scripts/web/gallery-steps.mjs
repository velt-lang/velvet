// web: apps/gallery in a browser (app-test.mjs), the whole kit: it starts, a button counts, another page opens, a field takes what is typed,
// the wheel scrolls, and it follows the browser's own text size.

export default async function gallery(hand) {
  await hand.tab.send("Emulation.setDeviceMetricsOverride", { width: 1040, height: 720, deviceScaleFactor: 1, mobile: false });
  await hand.open();
  console.log(`first picture after ${await hand.started()} ms`);
  await hand.keep("gallery");

  // The browser's text size twice as large and back, while the page is open; then from the start. (Looked at is the heading: further down something turns.)
  const textSize = (px) => hand.tab.send("Page.setFontSizes", { fontSizes: { standard: px } });
  const title = [250, 30, 500, 40];
  // (So wide that the names stand beside the page with the large text too.)
  const wide = (width) => hand.tab.send("Emulation.setDeviceMetricsOverride", { width, height: 720, deviceScaleFactor: 1, mobile: false });
  await wide(1280);
  const usual = await hand.seen(...title);
  await textSize(32);
  const large = await hand.other(usual, ...title);
  await hand.keep("gallery-text-200");
  await textSize(16);
  await hand.other(large, ...title);
  hand.check("the text is larger with the browser's own, and as it was after it", hand.last === usual);
  await textSize(32);
  await hand.open();
  await hand.started();
  hand.check("and it is so from the first picture on", (await hand.seen(...title)) === large);
  await textSize(16);
  await wide(1040);
  await hand.open();
  await hand.started();

  const saved = [604, 612, 120, 28];
  const never = await hand.seen(...saved);
  await hand.press(...SAVE);
  await hand.other(never, ...saved);
  hand.check("a press is counted", true);

  const buttons = await hand.seen(...title);
  await hand.press(...FIELDS);
  await hand.other(buttons, ...title);
  hand.check("another page opens", true);

  await hand.press(...NAME);
  // (Where the third letter will be, so that no caret is seen there: it blinks, and would be a change of its own.)
  const letters = [NAME[0] - 100, NAME[1] - 7, 20, 16];
  const empty = await hand.seen(...letters);
  await hand.type("Velvet web");
  await hand.other(empty, ...letters);
  hand.check("a field takes what is typed", true);
  await hand.keep("gallery-typed");

  const fields = await hand.seen(...title);
  await hand.wheel(620, 400, 240);
  await hand.other(fields, ...title);
  hand.check("the wheel scrolls the heading away", true);
  await hand.keep("gallery-scrolled");
  // As a screen reader does it.
  await hand.pressHeard("button", "Slider, Progress");
  await hand.heard('slider "Volume" value 30 orientation horizontal');
  await hand.tab.evaluate(`(() => { const e = document.querySelector('input[aria-label="Volume"]'); e.value = 75; e.dispatchEvent(new Event("input", { bubbles: true })); })()`);
  await hand.heard('slider "Volume" value 75 orientation horizontal');
  hand.check("a screen reader sets a slider", true);
  // One that counted twice would go back at once. A reader may hear of it in between, so each is looked at again after the next press.
  await hand.pressHeard("button", "Checkbox, Switch");
  await hand.heard('switch "Bluetooth" not checked');
  await hand.tap("switch", "Bluetooth");
  await hand.heard('switch "Bluetooth" checked');
  await hand.tap("switch", "Wi-Fi");
  const switches = await hand.heard('switch "Wi-Fi" not checked');
  hand.check("a tap on a switch counts once, and it stays so", switches.some((line) => line.trim() === 'switch "Bluetooth" checked'));
  await hand.pressHeard("button", "Accordion, Toggles");
  await hand.heard('button "Where are my files?" not expanded');
  await hand.tap("button", "Where are my files?");
  await hand.heard('button "Where are my files?" expanded');
  await hand.pressHeard("button", "Centre"); // (further down than the window reaches)
  const opened = await hand.heard('text "center"');
  hand.check("and one on an accordion opens it, for good", opened.some((line) => line.trim() === 'button "Where are my files?" expanded'));
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}

/** In points: the button "Save", the page "Field, Input" in the side bar, the first field on it. */
const [SAVE, FIELDS, NAME] = [[304, 625], [67, 249], [400, 215]];
