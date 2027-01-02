// web: Firefox and WebKitGTK behind the same calls that the tests make of Chromium (browser.mjs: `tab.send`, `tab.on`): those that our tests use, each by what
// the engine's own protocol has for it. So a test is one test for all of them. What an engine can't do throws, and names the call.
//
// `driver` is the engine (firefox.mjs, webkit.mjs): `evaluate(code, press)` gives { value } or { error } (`press`: as if somebody had just pressed something), `navigate(url)`, `actions(list)` as WebDriver has them and `letGo()` of all that they hold, `size(width, height)`,
// `cookies()`, `picture()`, `scripts(on)`, `close()`, and `free()` for what it has besides the browser; and it calls `tell(event, what)` for "load", "said", "threw", "asked" and "answered".

/** What can't be tried in an engine, by what its driver has: whoever runs tests says that it was left out, and doesn't count it as well. */
export class Cannot extends Error {
  constructor(what) {
    super(`web-test: ${what}`);
  }
}

/** WebDriver's letters for the keys that type nothing (https://w3c.github.io/webdriver/#keyboard-actions). */
const KEYS = { Backspace: "\uE003", Tab: "\uE004", Enter: "\uE006", Shift: "\uE008", Control: "\uE009", Alt: "\uE00A", Escape: "\uE00C", PageUp: "\uE00E", PageDown: "\uE00F", End: "\uE010",
  Home: "\uE011", ArrowLeft: "\uE012", ArrowUp: "\uE013", ArrowRight: "\uE014", ArrowDown: "\uE015", Insert: "\uE016", Delete: "\uE017", Meta: "\uE03D", ...Object.fromEntries(Array.from({ length: 12 }, (_, i) => [`F${i + 1}`, String.fromCharCode(0xE031 + i)])) };
const MODIFIERS = [[1, KEYS.Alt], [2, KEYS.Control], [4, KEYS.Meta], [8, KEYS.Shift]];
const BUTTONS = { left: 0, middle: 1, right: 2, back: 3, forward: 4 };
/** These only tell Chromium to do what the others do by themselves. */
const ITSELF = ["Page.enable", "Page.bringToFront", "Runtime.enable", "Network.enable", "Emulation.setFocusEmulationEnabled", "Emulation.setEmitTouchEventsForMouse"];

/** `name`: as it is said in an error. `calm`: what every page is told its user wants; the drivers set it when they start. */
export function asChromium(driver, name, calm) {
  const heard = new Map(), down = new Map();
  const say = (method, params) => heard.get(method)?.(params);
  driver.tell = (event, what) => {
    if (event === "load") say("Page.loadEventFired", {});
    if (event === "threw") say("Runtime.exceptionThrown", { exceptionDetails: { text: what, exception: { description: what } } });
    if (event === "said") say("Runtime.consoleAPICalled", { type: what.type, args: what.args.map((value) => ({ value })) });
    if (event === "asked") say("Network.requestWillBeSent", { request: what });
    if (event === "answered") say("Network.responseReceived", what);
  };
  /** Chromium answers when the page has heard of it all. The others may answer before: so the page is asked for a turn of its own after it. */
  const acts = async (actions) => {
    await driver.actions(actions);
    await driver.evaluate("new Promise((go) => setTimeout(go))").catch(() => {}); // (a press may have led to another page)
  };
  const pointer = (id, pointerType, actions) => ({ type: "pointer", id, parameters: { pointerType }, actions });
  const move = ({ x, y }) => ({ type: "pointerMove", x: Math.round(x), y: Math.round(y), duration: 0 });

  let at = "";
  const mouse = async ({ type, modifiers = 0, x, y, button = "left", deltaX = 0, deltaY = 0 }) => {
    if (modifiers !== 0) throw new Cannot(`${name} can't be told of a key that is held but was never pressed`);
    if (type === "mouseWheel") return acts([{ type: "wheel", id: "wheel", actions: [{ type: "scroll", x: Math.round(x), y: Math.round(y), deltaX, deltaY, duration: 0 }] }]);
    const then = type === "mouseMoved" ? [] : [{ type: type === "mousePressed" ? "pointerDown" : "pointerUp", button: BUTTONS[button] }];
    // (A press where the mouse is already moves nothing. In another page it is nowhere yet.)
    const now = `${[x, y, (await driver.evaluate("performance.timeOrigin").catch(() => ({}))).value]}`, stays = then.length > 0 && at === now;
    at = now;
    return acts([pointer("mouse", "mouse", [...(stays ? [] : [move({ x, y })]), ...then])]);
  };
  /** Chromium is told which fingers are there; WebDriver what each of them does. */
  const touch = async ({ type, touchPoints }) => {
    if (type === "touchCancel") throw new Cannot(`${name} can't take a touch away`);
    const now = new Map(touchPoints.map((at, i) => [at.id ?? i, at]));
    // (At the end those are named that are lifted; none: all.)
    const lifted = (id) => (type === "touchEnd" ? now.size === 0 || now.has(id) : !now.has(id));
    for (const id of [...down.keys()]) if (lifted(id)) {
      down.delete(id);
      await acts([pointer(`finger${id}`, "touch", [{ type: "pointerUp", button: 0 }])]);
    }
    for (const [id, at] of type === "touchEnd" ? [] : now) {
      await acts([pointer(`finger${id}`, "touch", [move(at), ...(down.has(id) ? [] : [{ type: "pointerDown", button: 0 }])])]);
      down.set(id, at);
    }
  };
  const key = ({ type, key, code, modifiers = 0, autoRepeat = false }) => {
    if (autoRepeat) throw new Cannot(`${name}'s driver holds no key until it repeats`);
    if (code === "") throw new Cannot(`${name}'s driver gives every key its place`);
    const value = KEYS[key] ?? key, held = MODIFIERS.filter(([bit, one]) => (modifiers & bit) !== 0 && one !== value).map(([, one]) => one);
    const [before, after] = type === "keyUp" ? [[], held] : [held, []];
    const act = (type) => (value) => ({ type, value });
    return acts([{ type: "key", id: "keys", actions: [...before.map(act("keyDown")), { type: type === "keyUp" ? "keyUp" : "keyDown", value }, ...after.map(act("keyUp"))] }]);
  };
  const evaluate = async ({ expression, userGesture = false }) => {
    await way;
    const { value, error } = await driver.evaluate(expression, userGesture);
    return error === undefined ? { result: { value } } : { result: {}, exceptionDetails: { text: error, exception: { description: error } } };
  };

  // A function of the page's that calls here (`Runtime.addBinding`): what it is given waits in the page until it is fetched.
  const bound = [];
  let over = false;
  const bind = (name) => driver.evaluate(`globalThis.${name} ??= (payload) => { (globalThis.velvetCalls ??= []).push({ name: ${JSON.stringify(name)}, payload }); }; 0`);
  const fetch = async () => {
    while (!over) {
      const { value } = await driver.evaluate("globalThis.velvetCalls?.splice(0) ?? null").catch(() => ({}));
      for (const call of value ?? []) say("Runtime.bindingCalled", call);
      await new Promise((go) => setTimeout(go, 4));
    }
  };
  /** The way to another page, until it is there: what is asked meanwhile is asked of that one, as in Chromium. */
  let way = Promise.resolve();
  const navigate = async (url) => {
    const going = driver.navigate(url);
    way = going.catch(() => {});
    await going;
    for (const name of bound) await bind(name);
  };

  const calls = {
    // (For a tap nothing has to be switched on. That the screen is one for fingers can't be said.)
    "Emulation.setTouchEmulationEnabled": () => {},
    "Runtime.addBinding": ({ name }) => {
      if (bound.length === 0) void fetch();
      bound.push(name);
      return bind(name);
    },
    "Runtime.evaluate": evaluate,
    "Page.addScriptToEvaluateOnNewDocument": async ({ source }) => {
      if (!driver.before) throw new Cannot(`${name}'s driver runs nothing before the page does`);
      return { identifier: await driver.before(source) };
    },
    "Page.removeScriptToEvaluateOnNewDocument": ({ identifier }) => driver.notBefore(identifier),
    "Page.navigate": ({ url }) => navigate(url),
    "Page.reload": () => navigate(null),
    "Page.captureScreenshot": async () => ({ data: await driver.picture() }),
    "Input.dispatchMouseEvent": mouse,
    "Input.dispatchTouchEvent": touch,
    "Input.dispatchKeyEvent": key,
    "Input.insertText": ({ text }) => evaluate({ expression: `document.execCommand("insertText", false, ${JSON.stringify(text)})`, userGesture: true }),
    "Emulation.setDeviceMetricsOverride": ({ width, height, deviceScaleFactor }) => driver.size(width, height, deviceScaleFactor || 1),
    "Emulation.clearDeviceMetricsOverride": () => {
      if (!driver.ownSize) throw new Cannot(`${name}'s driver keeps the size that it gave`);
      return driver.ownSize();
    },
    "Emulation.setScriptExecutionDisabled": ({ value }) => driver.scripts(!value),
    "Emulation.setEmulatedMedia": ({ features }) => {
      if (JSON.stringify(features) !== JSON.stringify(calm)) throw new Cannot(`${name} can't be told what its user wants once it runs`);
    },
    "Network.getCookies": async () => ({ cookies: await driver.cookies() }),
    "Network.clearBrowserCookies": () => driver.noCookies(),
  };
  const send = async (method, params = {}) => {
    if (ITSELF.includes(method)) return {};
    try {
      if (!calls[method]) throw new Cannot(`${name} has nothing for ${method}`);
      return (await calls[method](params)) ?? {};
    } catch (error) {
      // (Whoever gives up here may have a button down, and the next test would press it in vain.)
      if (error instanceof Cannot) await driver.letGo().catch(() => {});
      // (Nor does it know from then on where the mouse is: a press without a move would be in the page's corner.)
      at = "";
      down.clear();
      throw error;
    }
  };
  return {
    send,
    on: (method, fn) => heard.set(method, fn),
    leave() {
      over = true;
      return driver.close();
    },
    evaluate: async (expression) => (await send("Runtime.evaluate", { expression })).result.value,
  };
}
