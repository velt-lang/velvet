// castle: ordinary buttons of the page, over the canvas, and a line of text in its corner. (velvet/platform's platform.mjs says what such a module is,
// and its two halves.)

export default function again(host, page, start) {
  const asked = { again: 0, slow: 0, bounce: 35, quality: 0, hidden: start.hidden ? 1 : 0, sights: 0 };
  page.tell("begins");
  page.told = { asked: (what, n) => void (asked[what] = n) };
  const imports = {
    again_pressed: () => asked.again,
    again_slow: () => asked.slow,
    again_bounce: () => asked.bounce,
    again_quality: () => asked.quality,
    again_hidden: () => asked.hidden,
    again_modest: () => (start.modest ? 1 : 0),
    again_sights: () => asked.sights,
    again_said: (text) => page.tell("said", text),
  };
  return imports;
}

/** The page's half. */
again.page = (page, program) => {
  const made = (name, style, text = "") => Object.assign(document.createElement(name), { textContent: text, style });
  // (Fingers that turn and pinch mean the castle alone: the page neither scrolls nor grows, also where they begin on a button. To its edges, but for what a
  // tablet keeps for itself there.)
  document.querySelector("meta[name=viewport]").content = "width=device-width, initial-scale=1, viewport-fit=cover";
  document.documentElement.style.cssText += "; background: #1c2530; color: #e8dcc8; overscroll-behavior: none; touch-action: none; -webkit-user-select: none; user-select: none; -webkit-touch-callout: none";
  for (const name of ["gesturestart", "gesturechange"]) document.addEventListener(name, (e) => e.preventDefault(), { passive: false });
  const look = "font: 1rem system-ui, sans-serif; min-height: 3rem; min-width: 3rem; touch-action: manipulation; padding: .7rem 1.1rem; border: 0; border-radius: 2rem; color: #221a10; cursor: pointer; background: ";
  const bar = made("div", "position: fixed; left: calc(env(safe-area-inset-left) + .8rem); right: calc(env(safe-area-inset-right) + .8rem); bottom: calc(env(safe-area-inset-bottom) + 1.6rem); display: flex; flex-wrap: wrap; justify-content: center; gap: .6rem; pointer-events: none");
  const line = made("div", "position: fixed; left: calc(env(safe-area-inset-left) + .8rem); right: calc(env(safe-area-inset-right) + .8rem); top: calc(env(safe-area-inset-top) + .6rem); font: .8rem ui-monospace, monospace; color: #e8dcc8; text-shadow: 0 0 4px #000; pointer-events: none");
  const button = (text, back, press) => {
    const one = made("button", `${look}${back}; pointer-events: auto`, text);
    one.addEventListener("click", () => press(one));
    bar.append(one);
  };
  let times = 0;
  button("Build it up again", "#f0c890", () => program.tell("asked", "again", ++times));
  let slow = false;
  button("Slow motion", "#a8b4c4", (one) => {
    slow = !slow;
    one.setAttribute("aria-pressed", slow);
    one.style.background = slow ? "#f0c890" : "#a8b4c4";
    program.tell("asked", "slow", slow ? 1 : 0);
  });
  const names = ["Auto", "Best", "High", "Low"];
  /** The number of each, as castle's sizes.velt has them. */
  const numbers = [0, 3, 1, 2];
  let quality = 0;
  button("Quality: Auto", "#a8b4c4", (one) => {
    quality = (quality + 1) % names.length;
    one.textContent = `Quality: ${names[quality]}`;
    program.tell("asked", "quality", numbers[quality]);
  });
  const bounces = [["middle", 35], ["much", 50], ["little", 20]];
  let bounce = 0;
  button("Bounce: middle", "#a8b4c4", (one) => {
    bounce = (bounce + 1) % bounces.length;
    one.textContent = `Bounce: ${bounces[bounce][0]}`;
    program.tell("asked", "bounce", bounces[bounce][1]);
  });
  page.canvas.after(bar, line);
  let sights = 0;
  const seen = () => {
    program.tell("asked", "hidden", document.hidden ? 1 : 0);
    program.tell("asked", "sights", ++sights);
  };
  document.addEventListener("visibilitychange", seen);
  // (Only while there is a castle: where the app can't start or has stopped, the page says so in place of it.)
  let begun = false;
  const there = () => {
    bar.hidden = line.hidden = !begun || page.canvas.hidden;
    bar.style.display = bar.hidden ? "none" : "flex";
  };
  there();
  new MutationObserver(there).observe(page.canvas, { attributeFilter: ["hidden"] });
  program.told = {
    begins: () => void (begun = true, there()),
    said: (text) => void (line.textContent = text) };
  return { hidden: document.hidden, modest: matchMedia("(pointer: coarse)").matches };
};
