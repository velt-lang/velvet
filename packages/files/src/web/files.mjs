// files, in a browser: bytes by an address below the folder of the build: `native_web.velt` and `assets-page.velt` call these. (velvet/platform's platform.mjs says how
// a page takes such a module in.)

/** Why not: src/native.velt's. */
const [NONE, FAILED, DENIED, CHANGED] = [-1, -2, -3, -6];
/** The address of the folder that has the app's files: the page's own changes as a router goes on. */
let home = "";
let there = "";
let sizes = {};

export default function files() {
  const jobs = new Map();
  let last = 0;

  /** The bytes from `at` on, `count` of them; fewer when it ends before. A number: why not. */
  const bytesOf = async (path, at, count) => {
    const address = home + path.split("/").map(encodeURIComponent).join("/");
    // One that is wanted whole is asked for as such: then the server may pack it, and the browser keep it.
    const size = sizes[path.startsWith("assets/") ? path.slice(7) : `/${path}`];
    const whole = at === 0 && size === count;
    try {
      const answer = await fetch(address, whole ? {} : { headers: { Range: `bytes=${at}-${at + count - 1}` } });
      if (answer.status === 416) return CHANGED; // it ends before
      if (!answer.ok) return answer.status === 404 || answer.status === 410 ? NONE : answer.status === 401 || answer.status === 403 ? DENIED : FAILED;
      const all = new Uint8Array(await answer.arrayBuffer());
      // Another size than the list says: a newer version of the app lies there, and its pieces aren't where this one looks for them.
      if (answer.status === 206) {
        const now = /\/(\d+)$/.exec(answer.headers.get("content-range") ?? "")?.[1] ?? size;
        return Number(now) === size && all.length === count ? all : CHANGED;
      }
      // Not every server knows pieces: one that doesn't sends all of it, and says so by a 200.
      return all.length === size ? all.subarray(at, at + count) : CHANGED;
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
files.ready = async (host) => {
  home = host.home;
  const answer = await fetch(`${home}assets.json`);
  if (!answer.ok) return; // an app without files
  const text = await answer.text();
  try {
    const list = JSON.parse(text);
    if (list === null || typeof list !== "object" || Array.isArray(list)) throw new Error("no list");
    [there, sizes] = [text, list];
  } catch {
    // Many a server answers with its first page where there is nothing.
    console.warn("files: assets.json is no list of files: the app has none");
  }
};
