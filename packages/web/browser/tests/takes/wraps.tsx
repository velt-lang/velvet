// web (internal), a test's page: an app that loads by a package's own function, and never writes the word the package wraps.

import { component, mount } from "velvet/core";
import { say } from "./said";
import { shelf } from "./wrapper";

mount(component((cx) => {
  const all = shelf(cx, "Butler");
  say(all.state);
  return () => <p>{all.state}</p>;
}), document.getElementById("app")!);
