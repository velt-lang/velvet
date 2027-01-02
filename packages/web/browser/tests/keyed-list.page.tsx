// web: a list keeps who is who by its keys wherever a page writes it: in the render, in a function beside it, and in a slot.

import { Signal } from "velvet/core";
import type { Child, Define } from "velvet/core";
import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

let made = 0;
const Own = component<{ name: string }>(({ props }) => {
  const first = props.name;
  made++;
  return () => <i>{`${first}${props.name}`}</i>;
});
const List = component<Define.Slot<"rows">>(({ slots }) => () => <p>{slots.rows?.()}</p>);

test("a list with keys keeps who is who in the render, in a function and in a slot", async (root) => {
  const names = new Signal("a b c"), all = (): string[] => names.value.split(" ");
  const helped = (): Child => all().map((n) => <Own key={n} name={n} />);
  const ways: (() => Child)[] = [
    () => <p>{all().map((n) => <Own key={n} name={n} />)}</p>,
    () => <p>{helped()}</p>,
    () => <List slots={{ rows: () => all().map((n) => <Own key={n} name={n} />) }} />,
    () => <List slots={{ rows: () => helped() }} />,
  ];
  for (const [i, way] of ways.entries()) {
    names.value = "a b c", made = 0;
    const end = await shown(component(() => () => way()), root);
    const said = (): string => [...root.querySelectorAll("i")].map((it) => it.textContent).join(" ");
    same([i, said()], [i, "aa bb cc"]);
    names.value = "c b";
    await settled();
    same([i, said(), made], [i, "cc bb", 3]);
    end();
  }
});
