// web (internal), a test's page: an app whose spread holds an object of several properties under a name that it puts together, so that no file of the
// page writes it. It is left out, and a development build says so in a sentence.

import { component, mount } from "velvet/core";
import { say } from "./said";

const name = ["st", "yle"].join("");
const more: Record<string, unknown> = { title: "a title", [name]: { color: "red" } };
// (As a text it is an attribute as any, and needs nothing.)
const text: Record<string, unknown> = { [name]: "color: blue" };
const warned: string[] = [];
console.warn = (...all: unknown[]) => void warned.push(all.join(" "));

mount(component(() => () => <main><p {...more}>x</p><i {...text}>y</i></main>), document.getElementById("app")!);
say(`${document.querySelector("p")!.outerHTML}${document.querySelector("i")!.outerHTML} ${warned.join("|")}`);
