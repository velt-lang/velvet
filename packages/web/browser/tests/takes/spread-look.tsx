// web (internal), a test's page: an app whose spread holds an object of several properties that another file made, and named.

import { component, mount } from "velvet/core";
import { look } from "./look";
import { say } from "./said";

mount(component(() => () => <p {...look}>x</p>), document.getElementById("app")!);
say(document.querySelector("p")!.outerHTML);
