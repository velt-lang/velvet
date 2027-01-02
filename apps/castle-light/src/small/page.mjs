// castle-light, the small page: what it has of the browser: the canvas, its pictures, and two ordinary buttons. (velvet/platform's platform.mjs says what a
// module of a page is, and what its two halves are.)

export default function smallHost(host, page, start) {
  let { size, hits } = start;
  let turn = 0;
  page.told = {
    size: (now) => void (size = now),
    hit: () => void (hits += 1),
    turned: (by) => void (turn += by),
  };
  const imports = {
    page_canvas: () => host.surface(),
    page_width: () => size[0],
    page_height: () => size[1],
    /** How often the wall was hit or built up. */
    page_hits: () => hits,
    /** How far one went around it, in points. */
    page_turned: () => turn,
    page_frame: () => new Promise((done) => requestAnimationFrame((ms) => done(ms / 1000))),
  };
  return imports;
}

/** The page's half. */
smallHost.page = (page, program) => {
  const { canvas } = page;
  const size = () => [canvas.clientWidth, canvas.clientHeight].map((n) => Math.max(Math.round(n * Math.min(devicePixelRatio, 1920 / Math.max(canvas.clientWidth, 1))), 2));
  new ResizeObserver(() => program.tell("size", size())).observe(canvas);
  const button = document.createElement("button");
  button.style.cssText = "position: fixed; left: 50%; bottom: 1.5rem; transform: translateX(-50%); font: 1rem system-ui, sans-serif; padding: .6rem 1.2rem";
  let stands = true;
  const named = () => void (button.textContent = stands ? "Hit the wall" : "Build it up again");
  named();
  button.addEventListener("click", () => {
    stands = !stands;
    named();
    program.tell("hit");
  });
  canvas.after(button);
  canvas.addEventListener("pointermove", (e) => e.buttons & 1 && program.tell("turned", e.movementX));
  canvas.addEventListener("pointerdown", (e) => canvas.setPointerCapture(e.pointerId));
  return { size: size(), hits: 0 };
};
