// web: a text as the child of a <script> or a <style>: written as a server writes it, and left out of a script that runs.

import { Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

const HOSTILE = "</script><img src=x onerror=ran()>";

test("data in a script of a JSON type is the text a server writes, and the same value", async (root) => {
  const data = new Signal({ a: HOSTILE });
  await shown(component(() => () => <script type="application/ld+json">{JSON.stringify(data.value)}</script>), root);
  const text = (): string => root.querySelector("script")!.textContent!;
  same([text().includes("<"), JSON.parse(text())], [false, { a: HOSTILE }]);
  data.value = { a: "<b>" };
  await settled();
  same(text(), '{"a":"\\u003cb>"}');
});

test("a style's text has no < that could begin a tag, and is a style's all the same", async (root) => {
  const css = new Signal("p>b{color:red}</style><img src=x onerror=ran()>");
  await shown(component(() => () => <style>{css.value}{[" i{}", 1]}</style>), root);
  same(root.querySelector("style")!.textContent, "p>b{color:red}\\3c /style>\\3c img src=x onerror=ran()> i{}1");
  same(root.querySelector("img"), null);
});

test("a text that a program worked out is left out of a script that runs, whatever it is", async (root) => {
  const ran: string[] = [];
  // (What stands in the source runs, as a script does.)
  Object.assign(globalThis, { ran: () => ran.push("ran"), fixed: () => {} });
  const code = new Signal("ran()"), type = new Signal("application/ld+json"), more = { type: "application/ld+json" };
  await shown(component(() => () => (
    <main>
      <script>{code.value}</script>
      <script type="module">{code.value}</script>
      <script type="importmap">{`${code.value}`}</script>
      <script type={type.value}>{code.value}</script>
      <script {...more}>{code.value}</script>
      <script>fixed();{code.value}</script>
    </main>
  )), root);
  same([...root.querySelectorAll("script")].map((s) => s.textContent), ["", "", "", "", "", "fixed();"]);
  code.value = "ran();";
  await settled();
  same([[...root.querySelectorAll("script")].map((s) => s.textContent).join(""), ran], ["fixed();", []]);
});

test("only a text can stand in data and in a style: an element there is left out", async (root) => {
  const Part = component(() => () => <b>part</b>);
  await shown(component(() => () => (
    <main>
      <style>a{"{}"}<b>x</b><Part /></style>
      <script type="application/json">[1<i>x</i>]</script>
    </main>
  )), root);
  same([root.querySelector("style")!.textContent, root.querySelector("script")!.textContent, root.querySelector("b, i")], ["a{}", "[1]", null]);
});
