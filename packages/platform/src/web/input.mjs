// platform, in a browser: the keyboard's focus on the canvas, as the events of native/vui.h. (Mouse, fingers and keys are the next piece.)

const FOCUS = 7;

/** `say(event)`: an event happened. `signal`: ends it all. */
export function listen(canvas, say, _typing, _mac, signal) {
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
