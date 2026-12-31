// web: apps/hello in a browser (app-test.mjs): it starts, counts by a press, its clock goes on, and what is wrong is said in a sentence.

export default async function hello(hand) {
  await hand.tab.send("Emulation.setDeviceMetricsOverride", { width: 560, height: 340, deviceScaleFactor: 1, mobile: false });
  await hand.open();
  console.log(`first picture after ${await hand.started()} ms`);
  await hand.keep("hello");
  hand.check("the page has the app's title", await hand.tab.evaluate("document.title") === "hello");

  const count = [40, 90, 200, 60];
  const none = await hand.seen(...count);
  await hand.press(ADD, ROW);
  const one = await hand.other(none, ...count);
  hand.check("a press counts", one !== none);
  await hand.press(TAKE, ROW);
  hand.check("and another takes it back, to the very same picture", await hand.other(one, ...count) === none);
  await hand.keep("hello-pressed");

  const clock = [24, 230, 200, 40];
  await hand.other(await hand.seen(...clock), ...clock);
  hand.check("its clock goes on by itself", true);
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);

  await hand.open("Object.defineProperty((globalThis.Navigator ?? WorkerNavigator).prototype, 'gpu', { get: () => undefined });");
  const without = await hand.says();
  hand.check(`without WebGPU the page says so: ${without}`, without.includes("draws with WebGPU, which this browser doesn't give"));
  await hand.keep("hello-no-webgpu");
  await hand.open("setTimeout(() => (GPUQueue.prototype.submit = () => { throw new Error('broken on purpose'); }), 2500);");
  await hand.started();
  const stopped = await hand.says();
  hand.check(`and when it breaks later: ${stopped}`, stopped.startsWith("This app has stopped because of a fault."));
  await hand.open("const get = globalThis.fetch; globalThis.fetch = (what, ...more) => get(`${what}`.replace('program', 'nothing'), ...more);");
  const broken = await hand.says();
  hand.check(`and when it can't start: ${broken}`, broken.startsWith("This app couldn't start."));
}

/** The middle of the buttons "Add one" and "Take one", in points. */
const [ADD, TAKE, ROW] = [470, 368, 119];
