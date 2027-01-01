// web (internal), a test's page: an app with a spread on a tag whose object holds attributes and a handler and nothing else. No file of it writes the word
// that a look of several properties is given by, so its script has nothing of that.

import { component, mount } from "velvet/core";
import { say } from "./said";

const more = { title: "a title", lang: "en" };

mount(component(() => () => <p {...more}>x</p>), document.getElementById("app")!);
say(document.querySelector("p")!.outerHTML);
