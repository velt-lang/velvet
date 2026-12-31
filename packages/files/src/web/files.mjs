// files, in a browser: bytes by an address beside the page: `native_web.velt` and `assets-page.velt` call these. (velvet-platform's platform.mjs says how
// a page takes such a module in.)

/** Why not: src/native.velt's. */
const [NONE, FAILED, DENIED] = [-1, -2, -3];
let there = "";
let sizes = {};

export default function files() {
  const jobs = new Map();
  let last = 0;

  /** The bytes from `at` on, `count` of them; fewer when it ends before. A number: why not. */
  const bytesOf = async (path, at, count) => {
    const address = path.split("/").map(encodeURIComponent).join("/");
    // One that is wanted whole is asked for as such: then the server may pack it, and the browser keep it.
    const whole = at === 0 && sizes[path.replace(/^assets\//, "")] === count;
    try {
      const answer = await fetch(address, whole ? {} : { headers: { Range: `bytes=${at}-${at + count - 1}` } });
      if (answer.status === 416) return new Uint8Array(0); // it ends before
      if (!answer.ok) return answer.status === 404 || answer.status === 410 ? NONE : answer.status === 401 || answer.status === 403 ? DENIED : FAILED;
      const all = new Uint8Array(await answer.arrayBuffer());
      // Not every server knows pieces: one that doesn't sends all of it, and says so by a 200.
      return answer.status === 206 ? all.subarray(0, count) : all.subarray(at, at + count);
    } catch {
      return FAILED; // no connection, or it broke off
    }
  };

  const imports = {
    files_there: () => there,
    files_begin: (path, at, count) => (jobs.set(++last, { path, at, count, got: FAILED }), last),
    async files_run(id) {
      const job = jobs.get(id);
      job.got = await bytesOf(job.path, job.at, job.count);
    },
    files_got(id) {
      const { got } = jobs.get(id);
      return typeof got === "number" ? got : got.length;
    },
    files_end(id, into) {
      const { got } = jobs.get(id);
      jobs.delete(id);
      if (typeof got !== "number") into.set(got);
    },
  };
  return imports;
}

/** Before the program begins: which files there are, as it asks for that at once. */
files.ready = async () => {
  const answer = await fetch("assets.json");
  if (!answer.ok) return; // an app without files
  there = await answer.text();
  sizes = JSON.parse(there);
};
