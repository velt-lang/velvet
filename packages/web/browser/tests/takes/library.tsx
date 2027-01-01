// web (internal), a test's page: an app that loads nothing itself and shows a component of a package that does.

import { component, mount } from "velvet/core";
import { Books } from "./loads";

mount(component(() => () => <main><Books /></main>), document.getElementById("app")!);
