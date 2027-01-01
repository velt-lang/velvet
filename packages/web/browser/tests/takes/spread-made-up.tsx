// web (internal), a test's page: an app whose spread holds an object of several properties under a name that it puts together, so that no file of the
// page writes it. It is left out, and a development build says so in a sentence.

import { component, mount } from "velvet/core";
import { say } from "./said";

const name = ["st", "yle"].join("");
const more: Record<string, unknown> = { title: "a title", [name]: { color: "red" } };
const warned: string[] = [];
console.warn = (...all: unknown[]) => void warned.push(all.join(" "));

mount(component(() => () => <p {...more}>x</p>), document.getElementById("app")!);
say(`${document.querySelector("p")!.outerHTML} ${warned.join("|")}`);
