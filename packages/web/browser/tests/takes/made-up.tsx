// web (internal), a test's page: an app that reaches what loads by a name it puts together, so that no file of the page writes it. It is told so, in a sentence.

import { component, mount } from "velvet/core";
import { say } from "./said";

const name = ["use", "Data"].join("");

mount(component((cx) => {
  try {
    (cx as unknown as Record<string, (key: string, load: () => Promise<number>) => unknown>)[name]("n", async () => 1);
    say("it loaded");
  } catch (e) {
    say((e as Error).message);
  }
  return () => <p>x</p>;
}), document.getElementById("app")!);
