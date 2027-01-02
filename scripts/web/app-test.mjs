// web: app-test.mjs <built folder> <steps.mjs> [folder for pictures]: opens an app that `velt build --host velvet/wasm` made, in Chromium without
// a window ($BROWSER), and takes `steps`, that file's default export, with what a user does (`Hand`); its `odd` and `below` are for the server (serve.mjs). $LIMIT (30): seconds for each wait.
// Without a graphics card such a browser brings no canvas of WebGPU to the screen, so the picture is painted on a plain one (`copied`).

import { writeFileSync } from "node:fs";
import { resolve } from "node:path";
import { pathToFileURL } from "node:url";
import { until, withBrowser } from "./browser.mjs";
import { linesOf } from "./heard-lines.mjs";

const [folder, steps, pictures] = process.argv.slice(2);
// (Chromium's own card in software, where there may be no other.)
const flags = process.platform === "linux" ? ["--enable-unsafe-webgpu", "--use-webgpu-adapter=swiftshader"] : [];
let below = "/";
const LIMIT = Number(process.env.LIMIT ?? 30) * 1000;

/**
 * Runs in the page before its own code: pictures are copied to a plain canvas, and the next one waits until the last is there. (A card in
 * software is slower than the app: without that it had more and more to do, and what was copied came minutes late.)
 */
function prepare() {
  globalThis.velvetHost = { copied: true };
  const [put, map, next, cancel] = [CanvasRenderingContext2D.prototype.putImageData, GPUBuffer.prototype.mapAsync, requestAnimationFrame, cancelAnimationFrame];
  let [copying, last, picture] = [0, 0, -1];
  const waiting = new Map();
  CanvasRenderingContext2D.prototype.putImageData = function (...all) {
    put.apply(this, all);
    globalThis.velvetFirst ??= performance.now();
  };
  GPUBuffer.prototype.mapAsync = function (...all) {
    copying += 1;
    const done = map.apply(this, all);
    done.catch(() => {}).then(() => setTimeout(() => { copying -= 1; }));
    return done;
  };
  globalThis.requestAnimationFrame = (f) => {
    const id = ++last;
    const ask = (ms) => {
      // (Who asked for the same picture gets it too: else the first of them begins to copy, and those behind it would wait for ever.)
      if (copying > 0 && ms !== picture) return void waiting.set(id, next(ask));
      picture = ms;
      waiting.delete(id);
      f(ms);
    };
    waiting.set(id, next(ask));
    return id;
  };
  globalThis.cancelAnimationFrame = (id) => {
    cancel(waiting.get(id));
    waiting.delete(id);
  };
}

/** What a user does with a page, and sees of it. */
class Hand {
  constructor(tab) {
    this.tab = tab;
  }

  /** Opens the page, at `address` in its folder; `before` is code that runs in it first. */
  async open(before = "", address = "") {
    const { origin, send } = this.tab;
    if (this.before) await send("Page.removeScriptToEvaluateOnNewDocument", { identifier: this.before });
    const source = `(${prepare})(); ${before}`;
    this.before = (await send("Page.addScriptToEvaluateOnNewDocument", { source })).identifier;
    this.faults = [];
    await send("Page.navigate", { url: `${origin}${below}${address}` });
    await until("the page", () => this.tab.evaluate("document.readyState === 'complete'"), LIMIT);
  }

  /** The app has drawn something: when the browser was given the first picture, in ms after the page began. */
  async started() {
    await until("the first picture", () => this.tab.evaluate("globalThis.velvetFirst"), LIMIT);
    this.check("the picture has more than one colour", (await this.look(0, 0, 0, 0)).colours > 1);
    return Math.round(await this.tab.evaluate("velvetFirst"));
  }

  /** Of a part of the canvas, in points (no width: all of it): how many colours it has, and a number for how it looks. */
  async look(x, y, width, height) {
    return await this.tab.evaluate(`(() => { const c = document.querySelector("#app"); const s = devicePixelRatio;
      const { data } = c.getContext("2d").getImageData(${x} * s, ${y} * s, ${width} * s || c.width, ${height} * s || c.height);
      const all = new Uint32Array(data.buffer); let sum = 7; for (const p of all) sum = Math.imul(sum ^ p, 16777619) >>> 0;
      return { colours: new Set(all).size, sum }; })()`);
  }

  /** That part as a number: the same picture, the same number. */
  async seen(x, y, width, height) {
    this.last = (await this.look(x, y, width, height)).sum;
    return this.last;
  }

  /** Waits until that part is another than `was`, and gives it. */
  async other(was, x, y, width, height) {
    await until("another picture", async () => (await this.seen(x, y, width, height)) !== was, LIMIT);
    return this.last;
  }

  async press(x, y) {
    const mouse = (type, buttons) => this.tab.send("Input.dispatchMouseEvent", { type, x, y, button: "left", buttons, clickCount: 1 });
    await this.tab.send("Input.dispatchMouseEvent", { type: "mouseMoved", x, y });
    await mouse("mousePressed", 1);
    await mouse("mouseReleased", 0);
  }

  async type(text) {
    for (const key of text) {
      const code = /[a-z]/i.test(key) ? `Key${key.toUpperCase()}` : "Space";
      await this.tab.send("Input.dispatchKeyEvent", { type: "keyDown", key, code, text: key });
      await this.tab.send("Input.dispatchKeyEvent", { type: "keyUp", key, code });
    }
  }

  async wheel(x, y, deltaY) {
    await this.tab.send("Input.dispatchMouseEvent", { type: "mouseWheel", x, y, deltaX: 0, deltaY });
  }

  /** What the browser gives to screen readers of the page, once `has` is a line of it. */
  async heard(has) {
    const tree = async () => linesOf((await this.tab.send("Accessibility.getFullAXTree")).nodes);
    return await until(`${has}, heard`, async () => {
      const lines = await tree();
      return lines.some((line) => line.trim() === has) && lines;
    }, LIMIT);
  }

  /** Presses as a screen reader does: the element that has this role and name in the browser's tree. */
  async pressHeard(role, name) {
    const { nodes } = await this.tab.send("Accessibility.getFullAXTree");
    const { backendDOMNodeId: backendNodeId } = nodes.find((node) => node.role?.value === role && node.name?.value === name);
    const { object } = await this.tab.send("DOM.resolveNode", { backendNodeId });
    await this.tab.send("Runtime.callFunctionOn", { objectId: object.objectId, functionDeclaration: "function () { this.click(); }" });
  }

  /** A tap in the middle of what a screen reader finds by this role and name; as in Safari, a mouse's press follows where nobody refuses one. */
  async tap(role, name) {
    await this.tab.evaluate(`globalThis.asSafari ??= (addEventListener("touchend", (e) => {
      const { clientX, clientY } = e.changedTouches[0];
      for (const type of e.defaultPrevented ? [] : ["mousedown", "mouseup"]) {
        e.target.dispatchEvent(new MouseEvent(type, { clientX, clientY, detail: 1, bubbles: true, cancelable: true }));
      }
    }), true)`);
    const { nodes } = await this.tab.send("Accessibility.getFullAXTree");
    const { backendDOMNodeId: backendNodeId } = nodes.find((node) => node.role?.value === role && node.name?.value === name);
    const { model: { content: [left, top, , , right, bottom] } } = await this.tab.send("DOM.getBoxModel", { backendNodeId });
    await this.tab.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x: (left + right) / 2, y: (top + bottom) / 2 }] });
    await this.tab.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
  }

  /** The sentence that the page shows in place of the app; waits for one. */
  async says() {
    await until("a sentence", () => this.tab.evaluate("document.querySelector('#app').hidden"), LIMIT);
    return await this.tab.evaluate("document.querySelector('#says').innerText");
  }

  /** Keeps a picture of the whole page, when a folder is given for them. */
  async keep(name) {
    if (!pictures) return;
    const { data } = await this.tab.send("Page.captureScreenshot", { format: "png" });
    writeFileSync(resolve(pictures, `${name}.png`), Buffer.from(data, "base64"));
  }

  check(what, right) {
    console.log(`${right ? "ok  " : "FAIL"} ${what}`);
    if (!right) process.exitCode = 1;
  }
}

try {
  const { default: take, odd, below: at } = await import(pathToFileURL(resolve(steps)));
  below = at ?? below;
  await withBrowser(folder, { path: process.env.BROWSER, flags, odd, below }, async (tab) => {
    const hand = new Hand(tab);
    tab.on("Runtime.exceptionThrown", ({ exceptionDetails: e }) => hand.faults.push(e.exception?.description ?? e.text));
    tab.on("Runtime.consoleAPICalled", ({ type, args }) => type === "error" && hand.faults.push(args.map((a) => a.description ?? a.value).join(" ")));
    await tab.send("Runtime.enable");
    await tab.send("Page.enable");
    await tab.send("Page.bringToFront");
    try {
      await take(hand);
    } catch (error) {
      console.error(`the page says: ${await tab.evaluate("document.body.innerText")}\nits faults: ${hand.faults.join("; ") || "none"}`);
      await hand.keep("failed");
      throw error;
    }
  });
} catch (error) {
  console.error(error.stack ?? error);
  process.exitCode = 1;
}
