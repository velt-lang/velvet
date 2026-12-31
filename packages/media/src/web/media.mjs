// media, in a browser: PNG and JPEG files as pixels, by the browser's own decoder: `native_web.velt` calls these. (velvet-platform's platform.mjs says how a
// page takes such a module in.) All of it runs beside the page's thread, in a worker that is this very file.
//
// A canvas can't give the numbers of a file, as it keeps the colours with the alpha multiplied in. A texture of WebGL can.

/** `state`: media.h's. */
const [FINE, NO_DECODER] = [0, 3];

// The worker's side.

/** Two pixels, "200 100 50 1" and "10 20 30 0", in a PNG that names a gamma of 1.0: what a browser changes that can't give a file's own numbers. */
const PROBE = "iVBORw0KGgoAAAANSUhEUgAAAAIAAAABCAYAAAD0In+KAAAABGdBTUEAAYagMeiWXwAAABFJREFUeNpjOJFixMglIscAAArWAZxT1UjoAAAAAElFTkSuQmCC";
let gl;
let exact;

function pixelsOf(bitmap) {
  const { width, height } = bitmap;
  gl ??= new OffscreenCanvas(1, 1).getContext("webgl2", { antialias: false, depth: false });
  if (!gl || gl.isContextLost() || Math.max(width, height) > gl.getParameter(gl.MAX_TEXTURE_SIZE)) return null;
  const [texture, frame] = [gl.createTexture(), gl.createFramebuffer()];
  gl.bindTexture(gl.TEXTURE_2D, texture);
  gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL, gl.NONE);
  gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, bitmap);
  gl.bindFramebuffer(gl.FRAMEBUFFER, frame);
  gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, texture, 0);
  const pixels = new Uint8Array(width * height * 4);
  gl.readPixels(0, 0, width, height, gl.RGBA, gl.UNSIGNED_BYTE, pixels);
  const fine = gl.getError() === gl.NO_ERROR;
  gl.deleteFramebuffer(frame);
  gl.deleteTexture(texture);
  return fine ? pixels : null;
}

async function decoded(bytes) {
  const bitmap = await createImageBitmap(new Blob([bytes]), { premultiplyAlpha: "none", colorSpaceConversion: "none" });
  const { width, height } = bitmap;
  const pixels = pixelsOf(bitmap);
  bitmap.close();
  return { state: pixels ? FINE : NO_DECODER, width, height, pixels };
}

/** Whether this browser gives a file's own numbers. */
async function isExact() {
  const { pixels } = await decoded(Uint8Array.from(atob(PROBE), (c) => c.charCodeAt(0)));
  return `${pixels}` === "200,100,50,1,10,20,30,0";
}

async function answer({ data: { id, bytes } }) {
  // (What it refuses ours looks at: it may only have lacked the memory, and what is wrong has one wording.)
  let made = { state: NO_DECODER };
  if (await (exact ??= isExact().catch(() => false))) made = await decoded(bytes).catch(() => made);
  postMessage({ id, ...made }, made.pixels ? [made.pixels.buffer] : []);
}

/** The worker's name: the program too may be in one, and loads this file there, where it would make a needless context of WebGL at each message. */
const OURS = "velvet-media";
if (!globalThis.document && globalThis.name === OURS) addEventListener("message", answer);

// The page's side.

const PNG = 137;
const four = (bytes, at) => new DataView(bytes.buffer, bytes.byteOffset).getUint32(at);

/** Whether a browser may turn this one. */
function isTurned(png) {
  for (let at = 8; at + 12 <= png.length; at += four(png, at) + 12) if (four(png, at + 4) === 0x65584966) return true; // eXIf
  return false;
}

/** A JPEG without what a camera says of itself: a browser turns a picture by that. */
function withoutTurn(jpeg) {
  const parts = [jpeg.subarray(0, 2)];
  let at = 2;
  while (at + 4 <= jpeg.length && jpeg[at] === 255 && jpeg[at + 1] !== 0xda) {
    const end = at + 2 + (jpeg[at + 2] << 8 | jpeg[at + 3]);
    if (jpeg[at + 1] !== 0xe1) parts.push(jpeg.subarray(at, end));
    at = end;
  }
  return new Blob([...parts, jpeg.subarray(at)]);
}

export default function media() {
  const [jobs, waiting] = [new Map(), new Map()];
  let last = 0;
  let worker = null;

  const begin = () => {
    worker = new Worker(import.meta.url, { type: "module", name: OURS });
    worker.onmessage = ({ data }) => {
      waiting.get(data.id)(data);
      waiting.delete(data.id);
    };
    // It didn't start, or is gone: our own decoder takes what waits, and all after it.
    worker.onerror = () => {
      worker = undefined;
      for (const [, done] of waiting) done({ state: NO_DECODER });
      waiting.clear();
    };
  };
  const imports = {
    media_begin: (bytes) => (jobs.set(++last, { state: NO_DECODER, bytes: bytes.slice() }), last),
    async media_run(id) {
      const { bytes } = jobs.get(id);
      const made = await new Promise((done) => {
        if (worker === null) begin();
        if (!worker || (bytes[0] === PNG && isTurned(bytes))) return void done({ state: NO_DECODER });
        waiting.set(id, done);
        worker.postMessage({ id, bytes: bytes[0] === PNG ? bytes : withoutTurn(bytes) });
      });
      jobs.set(id, made);
    },
    media_state: (id) => jobs.get(id).state,
    media_width: (id) => jobs.get(id).width ?? 0,
    media_height: (id) => jobs.get(id).height ?? 0,
    media_end(id, into) {
      const { state, pixels } = jobs.get(id);
      jobs.delete(id);
      if (state === FINE) into.set(pixels);
    },
  };
  return imports;
}
