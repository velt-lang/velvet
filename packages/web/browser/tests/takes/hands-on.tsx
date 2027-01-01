// web (internal), a test's page: an app that hands its whole context on to another file, and never writes what that file takes from it.

import { component, mount } from "velvet/core";
import { books } from "./helper";
import { say } from "./said";

mount(component((cx) => {
  const all = books(cx);
  say(all.state);
  return () => <p>{all.state}</p>;
}), document.getElementById("app")!);
