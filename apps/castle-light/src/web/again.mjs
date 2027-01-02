// castle-light: an ordinary button of the page, over the canvas, and a line of text in its corner. (velvet/platform's platform.mjs says what such a module is, and its two halves.)

export default function again(host, page) {
  let pressed = 0;
  page.told = { pressed: () => void (pressed += 1) };
  const imports = { again_pressed: () => pressed, again_said: (text) => page.tell("said", text) };
  return imports;
}

/** The page's half. */
again.page = (page, program) => {
  const button = document.createElement("button");
  button.textContent = "Build it up again";
  button.style.cssText = "position: fixed; left: 50%; bottom: 1.5rem; transform: translateX(-50%); font: 1rem system-ui, sans-serif; " +
    "padding: .7rem 1.3rem; border: 0; border-radius: 2rem; background: #f0c890; color: #221a10; cursor: pointer";
  button.addEventListener("click", () => program.tell("pressed"));
  const line = document.createElement("div");
  line.style.cssText = "position: fixed; left: .8rem; top: .6rem; font: .8rem ui-monospace, monospace; color: #e8dcc8; text-shadow: 0 0 4px #000; " +
    "pointer-events: none";
  page.canvas.after(button, line);
  program.told = { said: (text) => void (line.textContent = text) };
};
