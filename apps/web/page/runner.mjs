// web: the smallest browser host: loads one Velt module and reports its output and end. `?messages` in the address: the halves of a module
// (velvet-platform's platform.mjs says what they are) speak by the browser's messages, and not by calls. `?worker`: the program is in a worker, for a build
// for threads; there this file is loaded once more, and its default export gives the program its host functions.

const MODE = globalThis.document ? location.search.slice(1) : "worker";
const MODULES = ["typing", "platform", "input", "text", "kept", "files", "media", "mixer", "sound"];
const modules = async () => Object.fromEntries(await Promise.all(MODULES.map(async (name) => [name, (await import(`./${name}.mjs`)).default])));

/**
 * The ends of the ways between halves, by the module's name, all by one port: so what is told is heard in the order in which it was told.
 * `listen`: all are there; what was told before waits until then.
 */
function over(port, hold = () => false) {
  const ends = new Map();
  const listen = () => (port.onmessage = ({ data: [name, what, ...given] }) => {
    const hear = () => ends.get(name).told[what](...given);
    if (name === "runner" || !hold(hear)) hear();
  });
  const end = (name) => {
    const it = { told: {}, tell: (...all) => port.postMessage([name, ...all], all.filter((one) => one instanceof MessagePort)) };
    ends.set(name, it);
    return it;
  };
  return { end, listen };
}

/** The same by calls: the page's ends, and the program's. */
function byCalls(hold) {
  const side = (held) => ({ ends: new Map(), before: [], held });
  const [page, program] = [side(hold), side(() => false)];
  const speaks = (mine, others) => ({
    end(name) {
      const it = { told: {}, tell(what, ...given) {
        const hear = () => others.ends.get(name).told[what](...given);
        if (others.before) others.before.push(hear);
        else if (name === "runner" || !others.held(hear)) hear();
      } };
      mine.ends.set(name, it);
      return it;
    },
    listen() {
      const told = mine.before;
      mine.before = null;
      for (const hear of told) hear();
    },
  });
  return [speaks(page, program), speaks(program, page)];
}

// Beside the program.

/** `end(name)`: that module's end of the way to the page. `running`: the program, before it begins. */
async function hosts({ canvas, starts, withGpu }, { end, listen }, running) {
  let rt;
  const { Deferred } = await import("./velt_web.mjs");
  const host = { canvas, Deferred, memory: () => rt.memory, starts: [], surface: () => 0 };
  const made = {};
  const runner = end("runner");
  // Each `act` of a test waits here for the runner's answer. What it set off was told before.
  const acts = new Map();
  let next = 0;
  runner.told = {
    answered(id, ok, value) {
      const { resolve, reject } = acts.get(id);
      acts.delete(id);
      if (ok) resolve(value);
      else reject(new Error(value));
    },
  };
  // A test looks at the page's console.
  if (!globalThis.document) for (const how of ["warn", "error"]) console[how] = (...all) => runner.tell("console", how, all.join(" "));
  const acted = (method, params) => new Promise((resolve, reject) => {
    // (What is to be otherwise where the program is, and not on the page.)
    if (method === "Runner.beside") return resolve(JSON.stringify((0, eval)(JSON.parse(params).expression) ?? null));
    acts.set(++next, { resolve, reject });
    runner.tell("act", next, method, params);
  });
  for (const [name, make] of Object.entries(await modules())) {
    await make.ready?.(host);
    made[`velvet:${name}`] = make(host, end(name), starts[name]);
  }
  if (withGpu) {
    const { gpuHost, openDevice } = await import("./gpu.mjs");
    made["velvet:gpu"] = gpuHost(await openDevice(), () => rt.memory, { copied: true, canvas }).imports;
  }
  listen();
  running.then((program) => {
    rt = program;
    for (const start of host.starts) start(rt);
  });
  return { "velvet:runner": { acted }, ...made };
}

export default ({ port, ...more }, running) => hosts(more, over(port), running);

// The page.

async function open() {
  const canvas = document.querySelector("#velvet-canvas");
  const output = document.querySelector("#output");
  const lines = [];
  const decoders = new Map([[1, new TextDecoder()], [2, new TextDecoder()]]);
  const result = (globalThis.velvetWebTest = { lines, done: false, exit: null, error: null, canvas });

  const say = (text) => {
    lines.push(text);
    output.textContent = lines.join("");
    sessionStorage.velvetSaid = output.textContent; // it outlives the page
  };
  const write = (stream, bytes) => {
    const text = (decoders.get(stream) ?? new TextDecoder()).decode(bytes, { stream: true });
    say(text);
    (stream === 2 ? console.error : console.log)(text);
  };
  const draw = () => {
    const context = canvas.getContext("2d", { alpha: false });
    canvas.width = Math.max(canvas.clientWidth, 8);
    canvas.height = Math.max(canvas.clientHeight, 8);
    context.fillStyle = "#f4f2ee";
    context.fillRect(0, 0, canvas.width, canvas.height);
  };

  const run = async () => {
    // While `velvetWebTest.held` is a list, what the program tells the page waits in it, for the test to let go.
    const hold = (hear) => Boolean(result.held?.push(hear));
    const { port1, port2 } = new MessageChannel();
    const [page, program] = MODE === "" ? byCalls(hold) : [over(port1, hold), MODE === "worker" ? null : over(port2)];
    if (MODE !== "") say(`(The halves of each module speak by messages${MODE === "worker" ? ", and the program is in a worker" : ""}.)\n`);
    const runner = page.end("runner");
    runner.told = {
      act: (id, method, params) => velvetAct(JSON.stringify({ id, method, params: JSON.parse(params) })),
      console: (how, text) => console[how](text),
    };
    result.answered = ({ id, ok, value }) => runner.tell("answered", id, ok, value);
    const [starts, shared] = [{}, { canvas }];
    for (const [name, make] of Object.entries(await modules())) starts[name] = make.page?.(shared, page.end(name));
    page.listen();
    const withGpu = (await fetch("./gpu.mjs")).ok;
    const wasm = fetch("./program.wasm").then((response) => {
      if (!response.ok) throw new Error(`no wasm: HTTP ${response.status}`);
      return response;
    });
    if (MODE === "worker") {
      const { runVelt } = await import("./velt_threads.mjs");
      const offscreen = canvas.transferControlToOffscreen();
      const data = { canvas: offscreen, port: port2, starts, withGpu };
      return await runVelt(wasm, { write, host: import.meta.url, data, transfer: [offscreen, port2] });
    }
    draw();
    const { loadVelt } = await import("./velt_web.mjs");
    let began;
    const running = new Promise((go) => (began = go));
    const rt = await loadVelt(wasm, { write, imports: await hosts({ canvas, starts, withGpu }, program, running) });
    began(rt);
    await running;
    rt.enter(() => rt.exports.velt_start());
    return await rt.done;
  };

  run().then((exit) => {
    result.exit = exit;
    result.done = true;
    say(`VELT_EXIT ${exit}\n`);
  }).catch((error) => {
    result.error = `${error?.stack ?? error}`;
    result.done = true;
    say(`VELT_ERROR ${result.error}\n`);
    console.error(result.error);
  });
}

if (globalThis.document) open();
