// web (internal), a test's page: a spread whose object of several properties came as data, so that no file of the page writes its name, in a page that a
// server wrote with it. What the server wrote stays at the takeover; a later change of it does nothing, and a development build says so in a sentence.

import { component, hydrate, Signal } from "velvet/core";
import { say } from "./said";

const name = ["st", "yle"].join("");
const warned: string[] = [];
console.warn = (...all: unknown[]) => void warned.push(all.join(" "));
// (As the server's page has it, which always has the code for it.)
const app = document.getElementById("app")!;
app.innerHTML = `<p title="a title" ${name}="color: red;">x</p>`;
const data = new Signal<Record<string, unknown>>(JSON.parse(`{"title":"a title","${name}":{"color":"red"}}`));

hydrate(component(() => () => <p {...data.value}>x</p>), app);
const taken = `${app.innerHTML} ${warned.length}`;
data.value = JSON.parse(`{"title":"another","${name}":{"color":"blue"}}`);
queueMicrotask(() => queueMicrotask(() => say(`${taken} ${app.innerHTML} ${warned.join("|")}`)));
