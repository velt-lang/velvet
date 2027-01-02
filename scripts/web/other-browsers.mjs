// web: Firefox and WebKitGTK behind the same calls that the tests make of Chromium (browser.mjs: `tab.send`, `tab.on`): those that our tests use, each by what
// the engine's own protocol has for it. So a test is one test for all of them. What an engine can't do throws, and names the call.
//
// `driver` is the engine (firefox.mjs, webkit.mjs): `evaluate(code)` gives { value } or { error }, `navigate(url)`, `actions(list)` as WebDriver has them, `size(width, height)`,
// `cookies()`, `picture()`, `scripts(on)`, `close()`; and it calls `tell(event, what)` for "load", "said", "threw", "asked" and "answered".

/** What can't be tried in an engine, by what its driver has: whoever runs tests says that it was left out, and doesn't count it as well. */
export class Cannot extends Error {
  constructor(what) {
    super(`web-test: ${what}`);
  }
}

/** WebDriver's letters for the keys that type nothing (https://w3c.github.io/webdriver/#keyboard-actions). */
const KEYS = { Backspace: "\uE003", Tab: "\uE004", Enter: "\uE006", Shift: "\uE008", Control: "\uE009", Alt: "\uE00A", Escape: "\uE00C", PageUp: "\uE00E", PageDown: "\uE00F", End: "\uE010",
  Home: "\uE011", ArrowLeft: "\uE012", ArrowUp: "\uE013", ArrowRight: "\uE014", ArrowDown: "\uE015", Insert: "\uE016", Delete: "\uE017", Meta: "\uE03D" };
const MODIFIERS = [[1, KEYS.Alt], [2, KEYS.Control], [4, KEYS.Meta], [8, KEYS.Shift]];
const BUTTONS = { left: 0, middle: 1, right: 2, back: 3, forward: 4 };
/** These only tell Chromium to do what the others do by themselves. */
const ITSELF = ["Page.enable", "Page.bringToFront", "Runtime.enable", "Network.enable", "Emulation.setFocusEmulationEnabled", "Emulation.setTouchEmulationEnabled", "Emulation.setEmitTouchEventsForMouse"];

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
  const pointer = (id, pointerType, actions) => ({ type: "pointer", id, parameters: { pointerType }, actions });
  const move = ({ x, y }) => ({ type: "pointerMove", x: Math.round(x), y: Math.round(y), duration: 0 });

  const mouse = ({ type, x, y, button = "left", deltaX = 0, deltaY = 0 }) => {
    if (type === "mouseWheel") return driver.actions([{ type: "wheel", id: "wheel", actions: [{ type: "scroll", x: Math.round(x), y: Math.round(y), deltaX, deltaY, duration: 0 }] }]);
    const then = type === "mouseMoved" ? [] : [{ type: type === "mousePressed" ? "pointerDown" : "pointerUp", button: BUTTONS[button] }];
    return driver.actions([pointer("mouse", "mouse", [move({ x, y }), ...then])]);
  };
  /** Chromium is told which fingers are there; WebDriver what each of them does. */
  const touch = async ({ type, touchPoints }) => {
    if (type === "touchCancel") throw new Cannot(`${name} can't take a touch away`);
    const now = new Map(touchPoints.map((at, i) => [at.id ?? i, at]));
    for (const id of [...down.keys()]) if (!now.has(id) || type === "touchEnd" && touchPoints.length === 0) {
      down.delete(id);
      await driver.actions([pointer(`finger${id}`, "touch", [{ type: "pointerUp", button: 0 }])]);
    }
    for (const [id, at] of now) {
      await driver.actions([pointer(`finger${id}`, "touch", [move(at), ...(down.has(id) ? [] : [{ type: "pointerDown", button: 0 }])])]);
      down.set(id, at);
    }
  };
  const key = ({ type, key, modifiers = 0 }) => {
    const value = KEYS[key] ?? key, held = MODIFIERS.filter(([bit, one]) => (modifiers & bit) !== 0 && one !== value).map(([, one]) => one);
    const [before, after] = type === "keyUp" ? [[], held] : [held, []];
    const act = (type) => (value) => ({ type, value });
    return driver.actions([{ type: "key", id: "keys", actions: [...before.map(act("keyDown")), { type: type === "keyUp" ? "keyUp" : "keyDown", value }, ...after.map(act("keyUp"))] }]);
  };
  const evaluate = async ({ expression }) => {
    const { value, error } = await driver.evaluate(expression);
    return error === undefined ? { result: { value } } : { result: {}, exceptionDetails: { text: error, exception: { description: error } } };
  };

  const calls = {
    "Runtime.evaluate": evaluate,
    "Page.navigate": ({ url }) => driver.navigate(url),
    "Page.reload": () => driver.navigate(null),
    "Page.captureScreenshot": async () => ({ data: await driver.picture() }),
    "Input.dispatchMouseEvent": mouse,
    "Input.dispatchTouchEvent": touch,
    "Input.dispatchKeyEvent": key,
    "Input.insertText": ({ text }) => evaluate({ expression: `document.execCommand("insertText", false, ${JSON.stringify(text)})` }),
    "Emulation.setDeviceMetricsOverride": ({ width, height }) => driver.size(width, height),
    "Emulation.setScriptExecutionDisabled": ({ value }) => driver.scripts(!value),
    "Emulation.setEmulatedMedia": ({ features }) => {
      if (JSON.stringify(features) !== JSON.stringify(calm)) throw new Cannot(`${name} can't be told what its user wants once it runs`);
    },
    "Network.getCookies": async () => ({ cookies: await driver.cookies() }),
  };
  const send = async (method, params = {}) => {
    if (ITSELF.includes(method)) return {};
    if (!calls[method]) throw new Cannot(`${name} has nothing for ${method}`);
    return (await calls[method](params)) ?? {};
  };
  return { send, on: (method, fn) => heard.set(method, fn), leave: () => driver.close(), evaluate: async (expression) => (await send("Runtime.evaluate", { expression })).result.value };
}
