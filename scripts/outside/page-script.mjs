// scripts/outside (tool): the script of an outside app's page, for page.mjs, start-page.mjs and full-page.mjs: of the app's own files as they were copied
// and of the packages as they were INSTALLED (by the app's velt.lock.json, out of the cache that `velt install` filled), never of a folder of this
// checkout but for Velvet's own half for a page. common/page/bundle.mjs, which makes the common apps' script, makes it and knows that half's names.

import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { bundle } from "../../common/page/bundle.mjs";

const ui = fileURLToPath(new URL("../../packages/web/browser", import.meta.url));

/** `contents`, which imports from the folder `app`, as the file `outfile`. `installed`: where `velt install` put the packages. */
export async function pageScript({ app, installed, contents, outfile }) {
  const { transform } = await import(pathToFileURL(join(ui, "transform.mjs")));
  /** The packages the app resolved to that aren't Velvet's own or Velt's, each with its folder; the longest name first. */
  const packages = JSON.parse(readFileSync(join(app, "velt.lock.json"), "utf8")).packages
    .filter((p) => !p.name.startsWith("velvet/") && !p.name.startsWith("velt/"))
    .map((p) => ({ name: p.name, folder: join(installed, `${p.name.replaceAll("/", ".")}-${p.version}`) }))
    .sort((a, b) => b.name.length - a.name.length);
  /** Where `name` leads: the package with the longest name that begins it, and the module in its `src` that the rest names. */
  function moduleOf(name) {
    const p = packages.find((p) => name === p.name || name.startsWith(`${p.name}/`));
    if (p === undefined) return null;
    const file = join(p.folder, "src", `${name === p.name ? "lib" : name.slice(p.name.length + 1)}.velt`);
    if (!existsSync(file)) throw new Error(`page-script: ${name} is not installed: no ${file}`);
    return file;
  }
  /** A package's own choice between two files: the one of `imports` in its manifest that a browser's script takes. */
  function halfOf(name, importer) {
    const p = packages.find((p) => importer.startsWith(join(p.folder, "src")));
    const [, choices] = p === undefined ? [] : readFileSync(join(p.folder, "package.velt"), "utf8").match(new RegExp(`"${name}": \\{([^}]*)\\}`)) ?? [];
    const [, file] = choices?.match(/\bbrowser: "([^"]+)"/) ?? choices?.match(/\bdefault: "([^"]+)"/) ?? [];
    return file === undefined ? null : join(p.folder, file);
  }
  const files = {
    name: "installed",
    setup(build) {
      build.onResolve({ filter: /^[^.]/ }, (args) => { const path = args.path.startsWith("#") ? halfOf(args.path, args.importer) : moduleOf(args.path); return path === null ? null : { path }; });
      build.onLoad({ filter: /\.velt$/ }, (args) => ({ contents: transform(args.path, readFileSync(args.path, "utf8")), loader: "ts" }));
    },
  };
  // (A file of the app is named without its ending, as Velt reads it.)
  await bundle({ contents, folder: app, ui, outfile, files, endings: [".velt", ".ts", ".tsx", ".js"] });
}
