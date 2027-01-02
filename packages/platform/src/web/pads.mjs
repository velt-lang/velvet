// platform, in a browser: gamepads (vui.h's `vui_pads_start` and what follows it), as native/common/pads.c has them for the desktops: a pad keeps its
// place while it is connected, its changes go to the window that has the keyboard, and that it came or went is told in any case. It is a module of its
// own, which only the page of a program that asks for gamepads has.
//
// A browser shows a pad to a page only once somebody has pressed something on it there, and tells no change: the page looks at each picture, and only while a
// pad is there and the program has the keyboard. (A page is asked for no dead zone: a stick is told as it is, as on a Mac and on Linux.)

const [PAD, BUTTON, AXIS] = [17, 18, 19];
const [PADS, BUTTONS, ALL] = [8, 17, 21];
const TRIGGERS = [6, 7];
/** A finger that only rests on a trigger presses nothing, and a stick at rest trembles by less than a step: native/linux/pads.c and native/common/pads.c. */
const [PRESSED, STEP] = [0.12, 0.01];
/** So long is the longest that a browser shakes at once (ms; the specification's advice), and so many bytes of a name are told. */
const [LONGEST, NAME] = [5000, 127];
const PAGE = 65536;

export default function padsHost(host, page) {
  /** Of each place: nothing, or its pad as the page told it. */
  const places = Array(PADS).fill(null);
  let names = 0;
  /** Which listening it is: the page says it with all that it tells, as what it says of an earlier one may come after its end. */
  let time = 0;
  const now = (take) => (of, ...given) => void (of === time && take(...given));
  page.told = {
    came: now((i, name, shakes) => (places[i] = { name, shakes, values: Array(ALL).fill(0), down: Array(BUTTONS).fill(false) })),
    went: now((i) => (places[i] = null)),
    part: now((i, which, value, down) => {
      places[i].values[which] = value;
      if (which < BUTTONS) places[i].down[which] = down;
    }),
  };
  const imports = {
    pads_start: () => page.tell("start", ++time),
    pads_stop() {
      time++;
      places.fill(null);
      page.tell("stop");
    },
    pad_connected: (i) => (places[i] ? 1 : 0),
    pad_name(i) {
      names ||= host.memory().grow(1) * PAGE;
      const to = new Uint8Array(host.memory().buffer, names, NAME + 1);
      // (`encodeInto` writes whole letters only.)
      to[new TextEncoder().encodeInto(places[i]?.name ?? "", to.subarray(0, NAME)).written] = 0;
      return names;
    },
    pad_value: (i, which) => places[i]?.values[which] ?? 0,
    pad_down: (i, button) => (places[i]?.down[button] ? 1 : 0),
    pad_rumble(i, strong, weak, seconds) {
      if (!places[i]?.shakes) return 0;
      page.tell("shake", i, strong, weak, seconds);
      return 1;
    },
  };
  return imports;
}

/** What the pad calls itself, without the numbers that Chrome puts behind it and Firefox before it. */
const nameOf = (id) => id.replace(/\s*\((STANDARD GAMEPAD\s*)?Vendor: .*\)$/, "").replace(/^[0-9a-f]{1,4}-[0-9a-f]{1,4}-/i, "");
const shakes = (pad) => pad.vibrationActuator?.playEffect !== undefined && (pad.vibrationActuator.effects?.includes("dual-rumble") ?? true);

/** The page's half (platform.mjs says what that is): gives `page.pads`, which input.mjs tells of the window and the keyboard. */
padsHost.page = (page, program) => {
  /** Of each place: nothing, or which of the browser's pads has it, and what was told of it. */
  const places = Array(PADS).fill(null);
  const strange = new Set();
  let [say, started, picture, time] = [null, false, 0, 0];

  /** Those that are there. One whose buttons the browser doesn't know has them in an order of its own: nobody could say which is which. */
  const all = () => {
    let found = [];
    try {
      found = [...(navigator.getGamepads?.() ?? [])].filter((pad) => pad?.connected);
    } catch { /* the page stands in another, which lets it have none */ }
    return found.filter((pad) => {
      if (pad.mapping === "standard") return true;
      if (!strange.has(pad.id)) console.warn(`velvet: the gamepad "${pad.id}": this browser doesn't know where its buttons are`);
      strange.add(pad.id);
      return false;
    });
  };
  const is = (place, pad) => place !== null && place.index === pad.index && place.id === pad.id;

  const part = (i, which, value, down) => {
    const place = places[i];
    if (place.values[which] === value && place.down[which] === down) return;
    [place.values[which], place.down[which]] = [value, down];
    program.tell("part", time, i, which, value, down);
    say?.(which < BUTTONS ? { kind: BUTTON, a: i, b: which, c: down ? 1 : 0, x: value } : { kind: AXIS, a: i, b: which - BUTTONS, x: value });
  };
  const rest = (i) => {
    for (let which = 0; which < ALL; which++) part(i, which, 0, false);
  };
  const take = (i, pad) => {
    for (let which = 0; which < ALL; which++) {
      const button = which < BUTTONS ? pad.buttons[which] : null;
      const was = places[i].values[which];
      const now = Math.min(Math.max((button ? button.value : pad.axes[which - BUTTONS]) || 0, -1), 1);
      const moved = Math.abs(now - was) > STEP || now === 0 || Math.abs(now) === 1;
      part(i, which, moved ? now : was, TRIGGERS.includes(which) ? now > PRESSED : button?.pressed ?? false);
    }
  };
  const look = () => {
    const found = all();
    places.forEach((place, i) => {
      if (place === null || found.some((pad) => is(place, pad))) return;
      rest(i);
      places[i] = null;
      program.tell("went", time, i);
      say?.({ kind: PAD, a: i, b: 0 });
    });
    for (const pad of found) {
      let i = places.findIndex((place) => is(place, pad));
      if (i < 0) {
        i = places.indexOf(null);
        if (i < 0) continue;
        places[i] = { index: pad.index, id: pad.id, values: Array(ALL).fill(0), down: Array(ALL).fill(false), shaken: 0 };
        program.tell("came", time, i, nameOf(pad.id), shakes(pad));
        say?.({ kind: PAD, a: i, b: 1 });
      }
      if (page.has && say) take(i, pad);
    }
  };
  const turn = () => {
    cancelAnimationFrame(picture);
    if (!started) return;
    look();
    if (page.has && say && places.some((place) => place !== null)) picture = requestAnimationFrame(turn);
  };
  for (const name of ["gamepadconnected", "gamepaddisconnected"]) addEventListener(name, turn);

  const shake = (i, strong, weak, seconds) => {
    const place = places[i];
    const motors = place && all().find((pad) => is(place, pad))?.vibrationActuator;
    if (!motors) return;
    const mine = ++place.shaken; // what an earlier one goes on with is no longer wanted
    const on = (left) => {
      if (mine !== place.shaken || !places.includes(place)) return;
      const duration = Math.min(left, LONGEST);
      motors.playEffect("dual-rumble", { duration, strongMagnitude: strong, weakMagnitude: weak })
        .then((how) => how === "complete" && left > duration && on(left - duration), () => {});
    };
    if (seconds > 0 && strong + weak > 0) on(seconds * 1000);
    else motors.reset?.().catch(() => {});
  };
  const still = () => places.forEach((place, i) => place?.shaken && shake(i, 0, 0, 0));

  page.pads = {
    open(to, signal) {
      say = to;
      places.forEach((place, i) => place && say({ kind: PAD, a: i, b: 1 }));
      signal.addEventListener("abort", () => {
        say = null;
        still();
        places.forEach((place, i) => place && rest(i));
      });
    },
    /** The window has the keyboard, and was told so: now what isn't at rest. */
    begin: turn,
    /** It loses it: for it, everything is let go. */
    end: () => places.forEach((place, i) => place && rest(i)),
  };
  program.told = {
    start(of) {
      [started, time] = [true, of];
      turn();
    },
    stop() {
      still();
      places.fill(null);
      started = false;
    },
    shake,
  };
};
