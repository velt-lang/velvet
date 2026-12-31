// Common app: everything that may stand between tags, also lists beside other things and lists in lists.

import { component } from "velvet";
import type { Child, Define } from "velvet";

const Box = component<{ id: string } & Define.Slot<"default">>(({ props, slots }) => () => <div id={props.id}>{slots.default?.()}</div>);

export const App = component(({ signal }) => {
  const open = signal(false);
  const names = signal<string[]>(["a", "b"]);
  const mixed = (): Child => {
    // (Written out in one it is refused by Velt, as `undefined` is one of a Child: to be put together when that is mended.)
    const inner: Child[] = [<i key="four">four</i>, "five"];
    const all: Child[] = [<b key="one">one</b>, "two", 3, null, open.value, inner];
    return all;
  };
  return () => (
    <main>
      <p id="nothing">{null}{undefined}{true}{false}{""}</p>
      <p id="numbers">{0}{-1.5}{1e21}</p>
      <p id="spaces">
        a {" "}
        b{" "}
        c
      </p>
      <p id="mixed">{mixed()}</p>
      <Box id="one">text</Box>
      <Box id="many">
        {names.value.map((n) => <i key={n}>{n}</i>)}
        <b>between</b>
        {names.value.map((n) => <u key={n}>{n}</u>)}
      </Box>
      <Box id="group">
        <>
          {open.value && <b>open</b>}
          {names.value.length}
        </>
        <></>
      </Box>
      <button id="more" onClick={() => { names.value = ["c", ...names.value]; }}>More</button>
      <button id="open" onClick={() => { open.value = !open.value; }}>Open</button>
    </main>
  );
});
