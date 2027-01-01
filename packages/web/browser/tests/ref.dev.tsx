// web: what a development build says about refs. (Built with `__DEV__` true: run.mjs.)

import { ref } from "velvet/core";
import { component } from "velvet/web/page";
import { html, same, shown, test } from "./kit";

test("development: a ref out of a spread is an error that says where to write it", async (root) => {
  const box = ref<HTMLElement>();
  const end = await shown(component(({ errorScope }) => {
    errorScope({ fallback: (e) => <i>{e.message}</i> });
    return () => <b {...{ ref: box, title: "t" }}>x</b>;
  }), root);
  same([html(root), box.current], ["<i>ref: write it on the tag itself, ref={…}: one out of a spread isn't taken</i>", null]);
  end();
});
