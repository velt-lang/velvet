// web: apps/gallery in a browser (app-test.mjs), the whole kit: it starts, a button counts, another page opens, a field takes what is typed,
// and the wheel scrolls.

export default async function gallery(hand) {
  await hand.tab.send("Emulation.setDeviceMetricsOverride", { width: 1040, height: 720, deviceScaleFactor: 1, mobile: false });
  await hand.open();
  console.log(`first picture after ${await hand.started()} ms`);
  await hand.keep("gallery");

  const saved = [604, 612, 120, 28];
  const never = await hand.seen(...saved);
  await hand.press(...SAVE);
  await hand.other(never, ...saved);
  hand.check("a press is counted", true);

  const title = [250, 30, 500, 40];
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
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}

/** In points: the button "Save", the page "Field, Input" in the side bar, the first field on it. */
const [SAVE, FIELDS, NAME] = [[304, 625], [67, 249], [400, 215]];
