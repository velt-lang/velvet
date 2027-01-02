// gpu, in a browser: what native/wgpu.c does, by the page's own WebGPU: `native_web.velt` calls these. (Plan: docs/epics/E33-web.md.)
//
//     const device = await openDevice();
//     const gpu = gpuHost(device, () => memoryOfTheModule);
//     loadVelt(module, { imports: { "velvet:gpu": gpu.imports } });
//
// The device is asked for before the program begins, as nothing here can wait. What is made has a number, from 1 on, in `things`;
// 0 is nothing. Errors of a pipeline or a pass come later than the call that made them: they are counted, kept for `error`, and
// told to the console.

const FORMATS = [undefined, "bgra8unorm", "rgba8unorm", "r8unorm", "rgba16float", "depth32float", "bgra8unorm-srgb", "rgba8unorm-srgb",
  "r16float", "rg16float", "r32float", "rg32float", "rgba32float", "depth24plus-stencil8"];
const BYTES = [0, 4, 4, 1, 8, 4, 4, 4, 2, 4, 4, 8, 16, 0];
const COMPARES = ["always", "less", "less-equal", "greater", "greater-equal", "equal", "not-equal", "never"];
const STENCILS = ["keep", "zero", "replace", "invert", "increment-clamp", "decrement-clamp", "increment-wrap", "decrement-wrap"];
const CULLS = ["none", "back", "front"];
/** Flat, layers, a cube. */
const SHAPES = 3;
const mix = (srcFactor, dstFactor) => ({ operation: "add", srcFactor, dstFactor });
const OVER = mix("one", "one-minus-src-alpha");
const LARGER = { operation: "max", srcFactor: "one", dstFactor: "one" };
const BLENDS = [undefined, { color: OVER, alpha: OVER }, { color: mix("one", "one"), alpha: mix("one", "one") },
  { color: mix("dst", "one-minus-src-alpha"), alpha: OVER },
  { color: OVER, alpha: LARGER }, { color: mix("one", "one"), alpha: LARGER }];
/** What the program may have copied through the lent piece at once. */
const MOST = 256 << 20;
const PAGE = 65536;
let testNoAdapter = false;
/** So many pictures the card may have that it isn't done with, as on a desktop (surface.velt). With more of them a drag or a press is seen later. */
const FLIGHTS = 2;
/** What the page says where the program has ended without a card. */
const GONE = "This app draws with the graphics card, which went away and didn't come back. Start the browser again, and load the page anew.";
/** A browser that says only after so long (ms) that an idle card is done. */
const LATE = 30;

/**
 * The card, with all that it allows; throws where the browser has none. A browser that has just begun says "none" until the
 * process that has its card runs (seen in Chrome on Windows, for 3 s), so it is asked again for `patience` ms.
 */
export async function openDevice(patience = 10000, least = false) {
  if (!navigator.gpu) throw new Error("this browser has no WebGPU, or the page isn't secure (https, or localhost)");
  if (testNoAdapter) throw new Error("this browser gives no graphics card");
  const until = performance.now() + patience;
  let adapter = testNoAdapter ? null : await navigator.gpu.requestAdapter();
  while (!adapter && performance.now() < until) {
    await new Promise((go) => setTimeout(go, 100));
    adapter = testNoAdapter ? null : await navigator.gpu.requestAdapter();
  }
  if (!adapter) throw new Error("this browser gives no graphics card");
  const requiredLimits = {};
  for (const name of ["maxStorageBuffersPerShaderStage", "maxSampledTexturesPerShaderStage", "maxBufferSize",
    "maxStorageBufferBindingSize", "maxTextureDimension2D", "maxTextureArrayLayers", "maxColorAttachmentBytesPerSample"]) {
    if (adapter.limits[name] !== undefined) requiredLimits[name] = adapter.limits[name];
  }
  if (least) {
    requiredLimits.maxStorageBuffersPerShaderStage = Math.min(adapter.limits.maxStorageBuffersPerShaderStage, 8);
    requiredLimits.maxSampledTexturesPerShaderStage = Math.min(adapter.limits.maxSampledTexturesPerShaderStage, 16);
  }
  const wanted = ["float32-filterable", "depth32float-stencil8", "timestamp-query"].filter((f) => adapter.features.has(f));
  const device = await adapter.requestDevice({ requiredLimits, requiredFeatures: wanted });
  device.velvetName = adapter.info?.description || adapter.info?.vendor || "a browser's card";
  return device;
}

/** What package.velt's `hostModules` names (velvet/platform's platform.mjs says what `host` is). `copied`: as for `gpuHost`. */
export default function gpu(host) {
  const made = gpuHost(host.device, host.memory, { tells: host.tells, copied: host.copied, canvas: host.canvas, drawn: () => host.drawn?.(), free: () => host.free?.() });
  host.full = () => made.full;
  host.fault = () => (made.givenUp ? GONE : undefined);
  let number = 0;
  host.surface = () => (number ||= made.surface());
  return made.imports;
}

/** Before the program begins: asks for the card. */
gpu.ready = async (host) => {
  try {
    host.device = await openDevice();
    host.tells = await tellsSoon(host.device.queue);
  } catch (error) {
    error.plain = navigator.gpu
      ? "This app draws with the graphics card, which this browser doesn't give it. Look whether graphics or hardware acceleration is switched off "
        + "in the browser's settings, or try another browser."
      : "This app draws with WebGPU, which this browser doesn't give it. Try a new version of Chrome, Edge or Safari, or of Firefox "
        + "on Windows or a Mac with Apple silicon, at an address that begins with https. An iPhone or an iPad has it from version 26 of its system on.";
    throw error;
  }
};

/** Calls back once the card is done with all that it was given; of a card that is gone at once. */
const done = (queue) => queue.onSubmittedWorkDone().catch(() => {});

/**
 * Whether a browser says soon that its card is done. Firefox looks for that ten times a second and no oftener (bugzilla.mozilla.org, 1870699). Asked of
 * a card that has nothing to do, so before the program begins.
 */
export async function tellsSoon(queue) {
  for (let i = 0; i < 3; i++) {
    const since = performance.now();
    queue.submit([]);
    await done(queue);
    // (The first answer may come just before the browser looks, by chance.)
    if (i > 0 && performance.now() - since < LATE) return true;
  }
  return false;
}

/**
 * The pictures that were handed over and that the card isn't done with. A browser takes as many as it is given: to a card that is behind they queue
 * up. `free`: called when there is room again. `tells`: what `tellsSoon` said. Where a browser tells late, two pictures for each time would be 20 a
 * second, so nothing is held back there. (It may have been another page that had the card then: after so many answers in a row that came soon, more
 * than can come between two looks of Firefox's, it is a browser that tells.)
 */
export function flights(free, tells = true) {
  const IN_A_ROW = 12;
  let [queue, count, soon] = [null, 0, 0];
  return {
    /** For each device: what the one before had is over with it. */
    begin(of) {
      [queue, count] = [of, 0];
    },
    shown() {
      const [of, since] = [queue, performance.now()];
      count += 1;
      done(of).then(() => {
        if (of !== queue) return;
        count -= 1;
        soon = performance.now() - since < LATE ? soon + 1 : 0;
        tells ||= soon === IN_A_ROW;
        if (count === FLIGHTS - 1) free();
      });
    },
    get full() { return tells && count >= FLIGHTS; },
  };
}

/**
 * A piece of the module's own memory, which Velt's allocator never had, for what is told in one call: the function gives where
 * room for so many bytes is. The same piece each time, a larger one when that is needed.
 */
export function lending(memory) {
  let [at, size] = [0, 0];
  return (bytes) => {
    if (bytes > MOST) throw new Error(`velvet: ${bytes} bytes at once: at most ${MOST}`);
    // (Also for nothing, when that is asked for first: 0 is no address to the program.)
    if (bytes > size || size === 0) {
      const pages = Math.ceil(Math.max(bytes, size * 2, 1) / PAGE);
      at = memory().grow(pages) * PAGE;
      size = pages * PAGE;
    }
    return at;
  };
}

/**
 * What the program is given of `device`. `memory`: the module's, asked anew each time, as a view of it dies when it grows.
 * `copied`: a picture is read back and painted on a plain canvas, for browsers that bring no canvas of WebGPU to the screen (headless
 * ones without a graphics card). `timed`: `timed` of the result has how long the card had for passes of each name.
 */
export function gpuHost(initialDevice, memory, { copied = false, timed = false, canvas = null, drawn = () => {}, free = () => {}, tells = true } = {}) {
  const flying = flights(free, tells);
  let device = initialDevice;
  const things = new Map();
  let next = 0;
  const keep = (thing) => (things.set(++next, thing), next);
  const get = (id) => {
    const thing = things.get(id);
    if (thing === undefined) throw new Error(`velvet:gpu: ${id} is nothing any more`);
    return thing;
  };
  // The card's memory for what the program has, by what it is: a view adds nothing to its texture.
  const held = { textures: 0, buffers: 0 };
  const drop = (id) => {
    const { kind, bytes = 0 } = things.get(id) ?? {};
    if (kind) held[kind] -= bytes;
    return things.delete(id);
  };
  const counted = (kind, bytes, thing) => {
    held[kind] += bytes;
    return keep({ ...thing, kind, bytes });
  };

  let [errors, error, lost, label, givenUp] = [0, "", false, "", false];
  let [generation, reopening, made, reopenError, least] = [1, null, null, "", false];
  const told = (what) => {
    errors += 1;
    error = `${what}`;
    console.error(`velvet:gpu: ${error}`);
  };
  const startReplacement = () => {
    if (reopening !== null || made !== null) return;
    reopening = openDevice(10000, least).then((next) => {
      reopening = null;
      if (givenUp) return void next.destroy(); // too late
      made = next;
      next.lost.then(() => {
        if (made !== next) return;
        made = null;
        // (The next one is asked for when the program asks: it knows when that is enough.)
        reopenError = "the new device is lost as well";
      });
    }, (why) => {
      reopenError = `${why?.message ?? why}`;
      reopening = null;
    });
  };
  const retire = () => {
    for (const thing of things.values()) {
      if (thing.canvas !== undefined || thing.hostCanvas) {
        thing.own?.destroy();
        thing.own = null;
        drop(thing.frame);
        thing.frame = 0;
        continue;
      }
      thing.buffer?.destroy();
      thing.texture?.destroy();
      thing.staging?.destroy();
      thing.lost = true;
      thing.kind = undefined;
    }
    held.buffers = 0;
    held.textures = 0;
    encoder = null; // retire the old device's recording
    pass = null;
    compute = null;
    if (timer !== null) {
      timer.set.destroy();
      timer.into.destroy();
      timer.read.destroy();
      timer = null;
    }
  };
  const install = () => {
    if (made === null) return false;
    retire();
    device = made;
    made = null;
    generation += 1;
    [lost, givenUp] = [false, false];
    error = "";
    reopenError = "";
    timer = makeTimer();
    [clock.names, clock.on, clock.busy] = [[], false, false];
    watch(device);
    return true;
  };
  const watch = (next) => {
    flying.begin(next.queue);
    next.addEventListener("uncapturederror", (e) => told(e.error.message));
    next.lost.then((why) => {
      if (next !== device) return;
      lost = true;
      error = `the device is lost: ${why.message}`;
      // (Another one is asked for when the program asks, which knows whether it still may.)
      free(); // it has to hear of it, in its next picture
    });
  };
  watch(device);
  const named = () => {
    const name = label;
    label = "";
    return name;
  };

  // One for lists, one for texts.
  const [lend, letters] = [lending(memory), lending(memory)];
  const bytes = (at, size) => new Uint8Array(memory().buffer, at, size);
  const text = (s) => {
    const all = new TextEncoder().encode(s);
    const at = letters(all.length + 1);
    const to = bytes(at, all.length + 1);
    to.set(all);
    to[all.length] = 0;
    return at;
  };

  let [encoder, pass, compute] = [null, null, null];
  let [submits, recordings] = [0, 0];
  const recording = () => {
    if (encoder === null) {
      encoder = device.createCommandEncoder();
      recordings += 1;
    }
    return encoder;
  };
  // What passes take: of all of a picture, from one that was shown to the next, as a picture may be handed over in several pieces. One
  // picture at a time (`on`), and of it as many passes as there is room for.
  const clock = { pictures: 0, times: {}, names: [], on: false, busy: false, took: 0 };
  const [MOST_TIMED, STAMP] = [512, 8];
  const makeTimer = () => timed && device.features.has("timestamp-query") ? {
    set: device.createQuerySet({ type: "timestamp", count: MOST_TIMED * 2 }),
    into: device.createBuffer({ size: MOST_TIMED * 2 * STAMP, usage: GPUBufferUsage.QUERY_RESOLVE | GPUBufferUsage.COPY_SRC }),
    read: device.createBuffer({ size: MOST_TIMED * 2 * STAMP, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }),
  } : null;
  let timer = makeTimer();
  const stamps = (name) => {
    if (timer === null || !clock.on || clock.names.length === MOST_TIMED) return undefined;
    const at = clock.names.push(name) * 2 - 2;
    return { querySet: timer.set, beginningOfPassWriteIndex: at, endOfPassWriteIndex: at + 1 };
  };
  const readTimes = (names, { read } = timer) => read.mapAsync(GPUMapMode.READ, 0, names.length * 2 * STAMP).then(() => {
    if (read !== timer?.read) return; // of a device that is gone
    const at = Array.from(new BigUint64Array(read.getMappedRange(0, names.length * 2 * STAMP)), Number);
    read.unmap();
    // (Passes overlap, and the card waits between pieces: only the time that some pass had counts.)
    let [until, took] = [0, 0];
    names.map((name, i) => ({ name, from: at[i * 2], to: at[i * 2 + 1] })).sort((a, b) => a.from - b.from).forEach(({ name, from, to }) => {
      const ms = Math.max(to - Math.max(from, until), 0) / 1e6;
      clock.times[name] = (clock.times[name] ?? 0) + ms;
      took += ms;
      until = Math.max(until, to);
    });
    [clock.took, clock.pictures, clock.busy] = [took, clock.pictures + 1, false];
  }, () => {});
  /** A picture was handed over: reads what it took, or begins to time the next. */
  const shown = () => {
    if (!timed || clock.busy) return;
    if (timer === null) {
      // (A browser that doesn't tell: until all is done, which is a little more.)
      const [since, of] = [performance.now(), device];
      clock.busy = true;
      of.queue.onSubmittedWorkDone().then(() => of === device && ([clock.took, clock.busy] = [performance.now() - since, false]), () => {});
      return;
    }
    const names = clock.names;
    clock.names = [];
    if (names.length > 0) {
      const own = device.createCommandEncoder();
      own.resolveQuerySet(timer.set, 0, names.length * 2, timer.into, 0);
      own.copyBufferToBuffer(timer.into, 0, timer.read, 0, names.length * 2 * STAMP);
      device.queue.submit([own.finish()]);
      [clock.busy, clock.on] = [true, false];
      readTimes(names);
      return;
    }
    clock.on = true;
  };
  const submit = () => {
    if (pass || compute) {
      error = "a pass is open: end it first";
      return 2;
    }
    if (lost) return 1;
    if (encoder !== null) {
      const done = encoder.finish();
      encoder = null;
      device.queue.submit([done]);
      submits += 1;
    }
    return 0;
  };

  const no = (name, instead) => () => {
    throw new Error(`velvet:gpu: ${name}: not in a browser${instead ? `: ${instead}` : ""}`);
  };

  const dimension = (shape, layers) => (shape === 2 ? (layers >= 12 ? "cube-array" : "cube") : shape === 1 ? "2d-array" : "2d");
  /** `target`: one level and layer, to be drawn into. */
  const wrap = (t, shape, mip, mips, layer, layers) => {
    const view = { dimension: dimension(shape, layers), baseMipLevel: mip, mipLevelCount: mips, baseArrayLayer: layer, arrayLayerCount: layers };
    return {
      ...t, mip, layer,
      view: t.texture.createView(view),
      target: t.texture.createView({ dimension: "2d", baseMipLevel: mip, mipLevelCount: 1, baseArrayLayer: layer, arrayLayerCount: 1 }),
    };
  };
  const write = (id, x, y, width, height, data, bytesPerRow) => {
    const t = get(id);
    if (!BYTES[t.format]) {
      error = "this format can't be written";
      return 1;
    }
    device.queue.writeTexture({ texture: t.texture, mipLevel: t.mip, origin: { x, y, z: t.layer } }, data,
      { bytesPerRow, rowsPerImage: height }, { width, height });
    return 0;
  };

  const numbers = (list) => list.split(",").map(Number);
  const rows = (list) => (list === "" ? [] : list.split(";").map(numbers));
  /** Whether `v` is none of the first `count` of its kind (the names of types.velt), which `gpu_error` then says: native/wgpu.c's `unknown`. */
  const unknown = (v, count, kind) => {
    if (Number.isInteger(v) && v >= 0 && v < count) return false;
    error = `${v} is no ${kind}`;
    return true;
  };
  const noShape = (shape) => unknown(shape, SHAPES, "Shape");
  const unknownFace = ([compare, ...steps]) => unknown(compare, COMPARES.length, "Compare") || steps.some((s) => unknown(s, STENCILS.length, "StencilOp"));
  const face = ([compare, fail, depthFail, passes]) => ({
    compare: COMPARES[compare], failOp: STENCILS[fail], depthFailOp: STENCILS[depthFail], passOp: STENCILS[passes],
  });
  const job = (code, compute, desc) => {
    const name = named();
    const module = device.createShaderModule({ code, label: name });
    return keep({ compute, desc: { label: name, layout: "auto", ...desc(module) }, made: null, error: "" });
  };
  /** What a shader reads through is asked of the pipeline once a group. */
  const pipeline = (made) => ({ made, layouts: [] });

  const start = (staging, size, row, padded, height) => {
    if (submit() !== 0) return 0;
    const read = { staging, size, row, padded, height, done: 0 };
    staging.mapAsync(GPUMapMode.READ).then(() => (read.done = 1), (e) => ((read.done = -1), (error = e.message)));
    return keep(read);
  };
  const staging = (size) => device.createBuffer({ size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ });

  const begin = (colors, depth, clearDepth, depthValue, clearStencil, stencil, dropDepth) => {
    const d = depth ? get(depth) : null;
    const after = dropDepth ? "discard" : "store";
    const depthStencilAttachment = d === null ? undefined : {
      view: d.target, depthLoadOp: clearDepth ? "clear" : "load", depthStoreOp: after, depthClearValue: depthValue,
      ...(d.format === 13 ? { stencilLoadOp: clearStencil ? "clear" : "load", stencilStoreOp: after, stencilClearValue: stencil } : {}),
    };
    const colorAttachments = colors.map(([color, resolve, clear, kept, r, g, b, a]) => ({
      view: get(color).target, resolveTarget: resolve ? get(resolve).target : undefined, loadOp: clear ? "clear" : "load",
      storeOp: resolve && !kept ? "discard" : "store", clearValue: { r, g, b, a },
    }));
    const name = named();
    pass = recording().beginRenderPass({ label: name, colorAttachments, depthStencilAttachment, timestampWrites: stamps(name) });
  };

  let painted = null;
  /** The picture of `s` as it is now, one at a time: what comes while one is on its way isn't shown. */
  const paint = (s) => {
    // (One that comes meanwhile is painted after it: the last picture always is.)
    s.late = s.painting;
    if (s.painting) return;
    s.painting = true;
    let done = null;
    painted = new Promise((go) => (done = go));
    const [{ width, height }, bytesPerRow] = [s, (s.width * 4 + 255) & ~255];
    const to = staging(bytesPerRow * height);
    const own = device.createCommandEncoder();
    own.copyTextureToBuffer({ texture: s.own }, { buffer: to, bytesPerRow }, { width, height });
    device.queue.submit([own.finish()]);
    to.mapAsync(GPUMapMode.READ).then(() => {
      const [from, image] = [new Uint8Array(to.getMappedRange()), new ImageData(width, height)];
      for (let y = 0; y < height; y++) {
        for (let x = 0; x < width; x++) {
          const [a, b] = [y * bytesPerRow + x * 4, (y * width + x) * 4];
          [image.data[b], image.data[b + 1], image.data[b + 2], image.data[b + 3]] = [from[a + 2], from[a + 1], from[a], 255];
        }
      }
      if (s.width === width && s.height === height) s.context.putImageData(image, 0, 0);
      to.destroy();
    }, () => {}).then(() => {
      s.painting = false;
      done();
      if (s.late && s.own && !lost) paint(s);
    });
  };

  const imports = {
    lend: (size) => lend(size),
    open: () => 0,
    called: (name) => void (label = name),
    gpu_open_none: no("VELVET_GPU=none"),
    gpu_calls: no("takeGpuCalls"),
    gpu_lost: () => (lost ? 1 : 0),
    gpu_generation: () => generation,
    gpu_reopen() {
      if (!lost) return 0;
      givenUp = false;
      if (install()) return 0;
      if (reopenError !== "") {
        error = `cannot reopen GPU: ${reopenError}`;
        reopenError = "";
        return 1;
      }
      startReplacement();
      return 0;
    },
    gpu_lose() {
      lost = true;
      error = "the device was lost by a test";
      device.destroy();
    },
    gpu_gives_up() {
      const late = made;
      [givenUp, made] = [true, null];
      late?.destroy();
    },
    gpu_error: () => text(error),
    gpu_error_count: () => errors,
    gpu_adapter_name: () => text(device.velvetName),
    gpu_memory: () => 0,
    gpu_most_buffers: () => least ? 8 : Math.min(device.limits.maxStorageBuffersPerShaderStage, 16),
    gpu_most_textures: () => least ? 16 : Math.min(device.limits.maxSampledTexturesPerShaderStage, 64),
    gpu_most_in_array: () => 0,

    gpu_buffer_new(size, usage) {
      if (lost) return 0;
      let u = GPUBufferUsage.COPY_DST;
      if (usage & 1) u |= GPUBufferUsage.STORAGE;
      if (usage & 2) u |= GPUBufferUsage.UNIFORM;
      if (usage & 4) u |= GPUBufferUsage.INDEX;
      if (usage & 8) u |= GPUBufferUsage.COPY_SRC;
      if (usage & 16) u |= GPUBufferUsage.INDIRECT;
      const all = Math.max((size + 3) & ~3, 4);
      return counted("buffers", all, { buffer: device.createBuffer({ size: all, usage: u, label: named() }), size });
    },
    buffer_write(b, offset, at, size) {
      if (size > 0) device.queue.writeBuffer(get(b).buffer, offset, memory().buffer, at, size);
      return 0;
    },
    buffer_write_bytes(b, offset, data, size) {
      if (size > 0) device.queue.writeBuffer(get(b).buffer, offset, data, 0, size);
      return 0;
    },
    // (Not destroyed: work that was recorded may still have it. The browser lets it go when nobody has it.)
    gpu_buffer_free: (b) => void drop(b),

    texture_new(width, height, format, usage, sampleCount, mipLevelCount, layers, shape) {
      let u = 0;
      if (usage & 1) u |= GPUTextureUsage.TEXTURE_BINDING | GPUTextureUsage.COPY_DST;
      if (usage & 2) u |= GPUTextureUsage.RENDER_ATTACHMENT;
      if (usage & 4) u |= GPUTextureUsage.STORAGE_BINDING;
      if (usage & 8) u |= GPUTextureUsage.COPY_SRC;
      if (unknown(format, FORMATS.length, "Format") || noShape(shape)) return 0;
      if (format === 0) {
        error = "0 is no Format a texture can have";
        return 0;
      }
      const texture = device.createTexture({
        size: { width, height, depthOrArrayLayers: layers }, format: FORMATS[format], usage: u, sampleCount, mipLevelCount, label: named(),
      });
      let bytes = 0;
      for (let m = 0; m < mipLevelCount; m++) bytes += Math.max(width >> m, 1) * Math.max(height >> m, 1);
      return counted("textures", bytes * layers * sampleCount * (BYTES[format] || 4), wrap({ texture, format, width, height }, shape, 0, mipLevelCount, 0, layers));
    },
    gpu_texture_view(id, shape, mip, mips, layer, layers) {
      const t = get(id);
      if (noShape(shape)) return 0;
      const [width, height] = [Math.max(t.width >> mip, 1), Math.max(t.height >> mip, 1)];
      return keep({ ...wrap(t, shape, t.mip + mip, mips, t.layer + layer, layers), width, height, kind: undefined });
    },
    texture_write: write,
    texture_write_at(id, x, y, w, h, at, row, halves) {
      if (!halves) return write(id, x, y, w, h, bytes(at, row * h), row);
      const whole = new Float32Array(memory().buffer, at, (row * h) / 2);
      return write(id, x, y, w, h, Uint16Array.from(whole, half), row);
    },
    gpu_texture_write_texture(to, from) {
      const [a, b] = [get(from), get(to)];
      const own = device.createCommandEncoder();
      own.copyTextureToTexture({ texture: a.texture, mipLevel: a.mip, origin: { x: 0, y: 0, z: a.layer } },
        { texture: b.texture, mipLevel: b.mip, origin: { x: 0, y: 0, z: b.layer } }, { width: a.width, height: a.height });
      device.queue.submit([own.finish()]);
      return 0;
    },
    gpu_texture_free: (t) => void drop(t),

    sampler_new(linear, repeat, mirror, smooth, compare, maxAnisotropy) {
      const [filter, address] = [linear ? "linear" : "nearest", mirror ? "mirror-repeat" : repeat ? "repeat" : "clamp-to-edge"];
      return keep(device.createSampler({
        addressModeU: address, addressModeV: address, addressModeW: address, magFilter: filter, minFilter: filter,
        mipmapFilter: smooth ? "linear" : "nearest", lodMaxClamp: 32, maxAnisotropy,
        ...(compare ? { compare: COMPARES[compare - 1] } : {}),
      }));
    },
    gpu_sampler_free: (s) => void drop(s),

    shader_new: (code) => keep(device.createShaderModule({ code })),
    gpu_shader_free: (s) => void drop(s),
    job_render(code, vertex, fragment, desc, targets) {
      const d = numbers(desc);
      const [format, blend, depthFormat, depthCompare, depthWrite, cull, strip, count] = d;
      const all = targets !== "" ? rows(targets) : format ? [[format, blend, 1]] : [];
      // (No pipeline is asked of the card for a number that means nothing: a table would give `undefined`, which is "none" to it.)
      const wrong = all.some(([f, b]) => unknown(f, FORMATS.length, "Format") || unknown(b, BLENDS.length, "Blend")) ||
        unknown(depthFormat, FORMATS.length, "Format") || unknown(depthCompare, COMPARES.length, "Compare") ||
        unknown(cull, CULLS.length, "Cull") || unknownFace(d.slice(8, 12)) || unknownFace(d.slice(12, 16));
      if (wrong) return keep({ refused: true, made: null, error });
      return job(code, false, (module) => ({
        vertex: { module, entryPoint: vertex },
        fragment: all.length > 0 || fragment !== "" ? {
          module, entryPoint: fragment,
          targets: all.map(([f, b, w]) => ({ format: FORMATS[f], blend: BLENDS[b], writeMask: w ? GPUColorWrite.ALL : 0 })),
        } : undefined,
        primitive: { topology: strip ? "triangle-strip" : "triangle-list", frontFace: "ccw", cullMode: CULLS[cull] },
        depthStencil: depthFormat ? {
          format: FORMATS[depthFormat], depthWriteEnabled: depthWrite !== 0, depthCompare: COMPARES[depthCompare],
          stencilFront: face(d.slice(8, 12)), stencilBack: face(d.slice(12, 16)), stencilReadMask: d[16], stencilWriteMask: d[17],
          depthBias: d[18], depthBiasSlopeScale: d[19],
        } : undefined,
        multisample: { count },
      }));
    },
    job_compute: (code, entryPoint) => job(code, true, (module) => ({ compute: { module, entryPoint } })),
    gpu_job_run(id) {
      const j = get(id);
      if (j.refused) return 2;
      j.made = j.compute ? device.createComputePipeline(j.desc) : device.createRenderPipeline(j.desc);
      return 0;
    },
    async job_made(id) {
      const j = get(id);
      if (j.lost || lost || j.refused) return j.refused ? 2 : 3;
      try {
        j.made = await (j.compute ? device.createComputePipelineAsync(j.desc) : device.createRenderPipelineAsync(j.desc));
        return 0;
      } catch (e) {
        j.error = e.message;
        return 2;
      }
    },
    gpu_job_error: (id) => text(get(id).error),
    gpu_job_take(id) {
      const { made, lost: gone } = get(id);
      drop(id);
      if (gone || lost) return 0;
      return made === null ? 0 : keep(pipeline(made));
    },
    gpu_pipeline_free: (p) => void drop(p),

    bindings_new(p, group, entries) {
      const { made, layouts } = get(p);
      layouts[group] ??= made.getBindGroupLayout(group);
      return keep(device.createBindGroup({
        layout: layouts[group],
        entries: rows(entries).map(([binding, kind, of, offset, size]) => {
          const thing = get(of);
          if (kind === 0) return { binding, resource: { buffer: thing.buffer, offset, size: size || undefined } };
          if (kind === 3) throw new Error("velvet:gpu: a list of textures: browsers have none");
          return { binding, resource: kind === 1 ? thing.view : thing };
        }),
      }));
    },
    gpu_bindings_free: (b) => void drop(b),

    // `handle`: the page's canvas handle, supplied by the platform adapter.
    gpu_surface_new: (handle) => {
      const host = get(handle);
      return keep({ canvas: host.canvas ?? host, context: null, frame: 0, width: 0, height: 0, hidden: false });
    },
    gpu_surface_configure(id, width, height, format, _vsync, _latency, clear) {
      const s = get(id);
      s.context ??= s.canvas.getContext(copied ? "2d" : "webgpu");
      [s.canvas.width, s.canvas.height, s.width, s.height, s.format] = [width, height, width, height, format];
      if (width <= 0 || height <= 0) {
        s.hidden = true;
        s.own?.destroy();
        s.own = null;
        return 0;
      }
      s.hidden = false;
      if (copied) {
        s.own?.destroy();
        const usage = GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.COPY_SRC;
        s.own = device.createTexture({ size: { width, height }, format: FORMATS[format], usage });
        return 0;
      }
      s.context.configure({ device, format: FORMATS[format], alphaMode: clear ? "premultiplied" : "opaque" });
      return 0;
    },
    gpu_surface_acquire(id) {
      const s = get(id);
      if (s.hidden || lost) return 0;
      if (!s.frame) {
        const texture = copied ? s.own : s.context.getCurrentTexture();
        s.frame = keep(wrap({ texture, format: s.format, width: s.width, height: s.height }, 0, 0, 1, 0, 1));
      }
      return s.frame;
    },
    // (The browser shows it by itself when this turn ends.)
    gpu_surface_present(id) {
      const s = get(id);
      if (s.hidden) return;
      drop(s.frame);
      s.frame = 0;
      shown();
      flying.shown();
      drawn();
      if (copied) paint(s);
    },
    gpu_surface_free: (s) => void drop(s),

    pass_begin(color, resolve, depth, clear, clearDepth, r, g, b, a, depthValue, clearStencil, stencil, dropDepth) {
      begin(color ? [[color, resolve, clear, 0, r, g, b, a]] : [], depth, clearDepth, depthValue, clearStencil, stencil, dropDepth);
    },
    pass_begin_targets(depth, clearDepth, depthValue, clearStencil, stencil, dropDepth, targets) {
      begin(rows(targets), depth, clearDepth, depthValue, clearStencil, stencil, dropDepth);
    },
    gpu_pass_viewport: (x, y, w, h, near, far) => pass?.setViewport(x, y, w, h, near, far),
    gpu_pass_stencil: (reference) => pass?.setStencilReference(reference),
    gpu_pass_pipeline: (p) => pass?.setPipeline(get(p).made),
    gpu_pass_bind: (group, b) => pass?.setBindGroup(group, get(b)),
    gpu_pass_scissor: (x, y, w, h) => pass?.setScissorRect(x, y, w, h),
    gpu_pass_index: (b, wide) => pass?.setIndexBuffer(get(b).buffer, wide ? "uint32" : "uint16"),
    gpu_pass_draw: (vertices, instances, first, firstInstance) => pass?.draw(vertices, instances, first, firstInstance),
    gpu_pass_draw_indexed: (n, instances, first, base, firstInstance) => pass?.drawIndexed(n, instances, first, base, firstInstance),
    gpu_pass_draw_indexed_indirect: (b, offset) => pass?.drawIndexedIndirect(get(b).buffer, offset),
    gpu_pass_end() {
      pass?.end();
      pass = null;
    },
    gpu_compute_begin() {
      const name = named();
      compute = recording().beginComputePass({ label: name, timestampWrites: stamps(name) });
    },
    gpu_compute_pipeline: (p) => compute?.setPipeline(get(p).made),
    gpu_compute_bind: (group, b) => compute?.setBindGroup(group, get(b)),
    gpu_compute_dispatch: (x, y, z) => compute?.dispatchWorkgroups(x, y, z),
    gpu_compute_dispatch_indirect: (b, offset) => compute?.dispatchWorkgroupsIndirect(get(b).buffer, offset),
    gpu_compute_end() {
      compute?.end();
      compute = null;
    },
    gpu_submit: submit,
    gpu_recording: () => (encoder ? recordings : 0),
    gpu_idle_new() {
      device.pushErrorScope("validation");
      if (submit() !== 0) {
        device.popErrorScope().catch(() => {});
        return 0;
      }
      const idle = { done: 0 };
      const scope = device.popErrorScope().then((problem) => problem, () => ({ lost: true }));
      const work = device.queue.onSubmittedWorkDone().then(() => null, () => ({ lost: true }));
      Promise.all([scope, work]).then(([problem, failure]) => {
        if (lost || problem?.lost || failure?.lost) {
          idle.done = -1;
        } else if (problem !== null) {
          told(problem.message);
          idle.done = -1;
        } else {
          idle.done = 1;
        }
      });
      return keep(idle);
    },
    gpu_idle_done: (i) => { const idle = get(i); return lost || idle.lost ? -1 : idle.done; },
    gpu_idle_free: (i) => void drop(i),
    gpu_submits: () => submits,
    gpu_unsent: () => 0,
    gpu_answered: () => submits,
    gpu_untimed: () => 0,
    gpu_time: (on) => (on ? 1 : 0),
    gpu_timed_name: () => text(""),
    gpu_timed_submit: () => 0,

    gpu_buffer_read_start(id, offset, size) {
      const to = staging(size);
      recording().copyBufferToBuffer(get(id).buffer, offset, to, 0, size);
      return start(to, size, 0, 0, 0);
    },
    gpu_texture_read_start(id) {
      const t = get(id);
      const row = t.width * BYTES[t.format];
      if (!row) {
        error = "this format can't be read back";
        return 0;
      }
      const padded = (row + 255) & ~255;
      const to = staging(padded * t.height);
      recording().copyTextureToBuffer({ texture: t.texture, mipLevel: t.mip, origin: { x: 0, y: 0, z: t.layer } },
        { buffer: to, bytesPerRow: padded, rowsPerImage: t.height }, { width: t.width, height: t.height });
      return start(to, row * t.height, row, padded, t.height);
    },
    gpu_read_done: (r) => { const read = get(r); return lost || read.lost ? -1 : read.done; },
    gpu_read_wait: no("a read that keeps the thread", "use the one that ends in Async (readAsync, readU32Async)"),
    read_take(id, size, halves) {
      const r = get(id);
      const from = new Uint8Array(r.staging.getMappedRange());
      let all = from;
      if (r.row) {
        all = new Uint8Array(r.row * r.height);
        for (let y = 0; y < r.height; y++) all.set(from.subarray(y * r.padded, y * r.padded + r.row), y * r.row);
      }
      let at;
      if (halves) {
        const some = new Uint16Array(all.buffer, all.byteOffset, size / 2);
        at = lend(size * 2);
        new Float32Array(memory().buffer, at, size / 2).set(Float32Array.from(some, whole));
      } else {
        at = lend(size);
        bytes(at, size).set(all.subarray(0, size));
      }
      r.staging.unmap();
      return at;
    },
    gpu_read_free(r) {
      get(r).staging.destroy();
      drop(r);
    },
    gpu_wait: no("waitForGpu", "nothing can wait there; what is read comes by readAsync"),
  };
  imports.gpu_test_layer = no("gpu_test_layer");
  imports.gpu_test_least = (on) => { least = on !== 0; };
  imports.gpu_test_no_adapter = (on) => { testNoAdapter = on !== 0; };
  imports.gpu_test_held = (kind) => [held.buffers, held.textures, things.size][kind];
  const surface = () => canvas === null ? 0 : keep({ canvas, hostCanvas: true });
  imports.gpu_test_surface = surface;
  for (const name of ["gpu_test_ghost", "gpu_test_ghost_read", "gpu_test_opaque", "gpu_test_gives_up"]) imports[name] = no(name);
  return {
    imports,
    /** The number by which a program names the page's canvas. */
    surface,
    /** The card has as many pictures as it may: the next one waits for `free`. (A lost one has none, and the program has to hear of it.) */
    get full() { return !lost && flying.full; },
    /** The program has stopped to ask for another card. */
    get givenUp() { return lost && givenUp; },
    /** How many things the program has, and how many errors there were. */
    get things() { return things.size; },
    /** Bytes of the card's memory in its textures and its buffers. (Not the pictures of the canvas itself.) */
    get held() { return held; },
    get errors() { return errors; },
    /** With `timed`: pictures that were timed, milliseconds of all of them for each name, and what the last one took. */
    get timed() { return clock; },
    /** With `copied`: when the last picture is on the canvas. */
    get painted() { return painted; },
  };
}

const f32 = new Float32Array(1);
const same = { f: f32, u: new Uint32Array(f32.buffer) };

/** A float as a half's bits, to the nearest (even). */
function half(v) {
  same.f[0] = v;
  const x = same.u[0];
  const [sign, e, m] = [(x >>> 16) & 0x8000, (x >>> 23) & 255, x & 0x7fffff];
  if (e === 255) return sign | 0x7c00 | (m ? 0x200 : 0);
  const to = e - 112;
  if (to >= 31) return sign | 0x7c00;
  const whole = to <= 0 ? m | 0x800000 : m;
  const shift = to <= 0 ? 14 - to : 13;
  if (shift > 24) return sign;
  const cut = (to <= 0 ? 0 : to << 10) + (whole >>> shift);
  const [rest, middle] = [whole & ((1 << shift) - 1), 1 << (shift - 1)];
  return sign | (cut + (rest > middle || (rest === middle && cut & 1) ? 1 : 0));
}

/** The other way. */
function whole(h) {
  const [sign, e, m] = [h & 0x8000 ? -1 : 1, (h >> 10) & 31, h & 1023];
  if (e === 31) return m ? NaN : sign * Infinity;
  return e === 0 ? sign * m * 2 ** -24 : sign * (1 + m / 1024) * 2 ** (e - 15);
}
