// web: what a development build says about inputs. (Built with `__DEV__` true: run.mjs.)

import { component } from "velvet/web/page";
import { html, same, shown, test } from "./kit";

test("development: a model on a file's input is an error that says where its files are read", async (root) => {
  const end = await shown(component(({ signal, errorScope }) => {
    const names = signal<string[]>([]);
    errorScope({ fallback: (e) => <i>{e.message}</i> });
    return () => <input type="file" model={names} />;
  }), root);
  same(html(root), "<i>model: a file's input has none, a browser lets nobody set it: read its files in onChange</i>");
  end();
});
