// endless: a quiet line on the page about how one goes through the city, which goes by itself. (velvet/platform's platform.mjs says what such a module is, and
// its two halves.)

/** So long it stays, in seconds; it goes as soon as somebody knows, too. */
const STAYS = 9;

export default function help(host, page, start) {
  return { help_shown: () => page.tell("shown"), help_asked: (n) => start.at[n] ?? NaN };
}

/** The page's half. */
help.page = (page, program) => {
  // (Fingers mean the city alone: the page neither scrolls nor grows, nothing is selected, and it goes to the edges.)
  document.querySelector("meta[name=viewport]").content = "width=device-width, initial-scale=1, viewport-fit=cover";
  document.documentElement.style.cssText += "; background: #14131c; color: #cfc4b8; overscroll-behavior: none; touch-action: none; -webkit-user-select: none; user-select: none; -webkit-touch-callout: none";
  for (const name of ["gesturestart", "gesturechange"]) document.addEventListener(name, (e) => e.preventDefault(), { passive: false });
  const line = document.createElement("div");
  line.id = "help";
  line.setAttribute("role", "status");
  line.style.cssText = "position: fixed; left: calc(env(safe-area-inset-left) + 1rem); right: calc(env(safe-area-inset-right) + 1rem); bottom: calc(env(safe-area-inset-bottom) + 1.6rem); text-align: center; font: .95rem/1.5 system-ui, sans-serif; color: #efe6da; text-shadow: 0 0 .5rem #000, 0 0 .15rem #000; opacity: 0; transition: opacity 1.2s; pointer-events: none";
  page.canvas.after(line);
  const gone = () => void (line.style.opacity = "0");
  program.told = {
    shown: () => {
      line.textContent = matchMedia("(pointer: coarse)").matches
        ? "One finger looks. Two fly: push them forward, part them to rise. A tap lands."
        : "WASD and the mouse: fly. Space and Q: up and down. G lands. N: another city.";
      line.style.opacity = ".85";
      setTimeout(gone, STAYS * 1000);
    },
  };
  // (Where somebody wants to stand: #at=x,z, and behind that how far to turn to the right, in degrees, and how high.)
  const at = /^#at=([-\d.,]+)$/.exec(location.hash)?.[1].split(",").map(Number) ?? [];
  return { at };
};
