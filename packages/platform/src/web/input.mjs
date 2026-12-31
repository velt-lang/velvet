// platform, in a browser: the keyboard's focus on the canvas, as the events of native/vui.h. (Mouse, fingers and keys are the next piece.)

const FOCUS = 7;

/** Gives `host.listen` (platform.mjs says what `host` is), for one window after another. */
export default function inputHost(host) {
  host.listen = (say, typing, mac, signal) => listen(host.canvas, say, typing, mac, signal);
  // (A page has only the modules that its program calls: so each window asks for this one.)
  const imports = {
    input_open: () => {},
  };
  return imports;
}

/** `say(event)`: an event happened. `signal`: ends it all. */
function listen(canvas, say, _typing, _mac, signal) {
  let focused = false;
  const focus = (has) => {
    if (has === focused) return;
    focused = has;
    say({ kind: FOCUS, a: has ? 1 : 0 });
  };
  canvas.addEventListener("focus", () => focus(true), { signal });
  canvas.addEventListener("blur", () => focus(false), { signal });
  // (It may have the focus already.)
  return { focused: () => focus(document.activeElement === canvas && document.hasFocus()) };
}
