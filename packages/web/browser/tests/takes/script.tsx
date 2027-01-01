// web (internal), a test's page: an app that loads by a file that is a script (a package that comes built), and never writes what that file takes from the context.

import { component, mount } from "velvet/core";
import { shelf } from "./built.mjs";
import { say } from "./said";

mount(component((cx) => {
  const all = shelf(cx);
  say(all.state);
  return () => <p>{all.state}</p>;
}), document.getElementById("app")!);
