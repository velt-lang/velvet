// Common app: a ref to an element, for what only an element can do: the program puts the focus into a field, also into one that has just come.

import { component, ref } from "velvet";
import type { Ref, UiInput } from "velvet";

/** A field that takes the focus when it comes. The ref is its parent's, who asks later whether the field is still there. */
const More = component<{ field: Ref<UiInput>; onFocus: () => void }>(({ props, onMounted }) => {
  onMounted(() => props.field.current?.focus());
  return () => <input id="more" ref={props.field} onFocus={props.onFocus} />;
});

export const App = component(({ signal }) => {
  // (On a server there is no element: a ref stays empty there.)
  const name = ref<UiInput>();
  const more = ref<UiInput>();
  const where = signal("nowhere");
  const open = signal(false);
  return () => (
    <main>
      <input id="name" ref={name} onFocus={() => { where.value = "name"; }} />
      {open.value && <More field={more} onFocus={() => { where.value = "more"; }} />}
      <p id="where">{where.value}</p>
      <button id="to-name" onClick={() => { name.current?.focus(); }}>To the name</button>
      <button id="to-more" onClick={() => { open.value = true; }}>More</button>
      <button id="less" onClick={() => { open.value = false; }}>Less</button>
      <button id="to-gone" onClick={() => { where.value = more.current === null ? "gone" : "still there"; }}>Where is it</button>
    </main>
  );
});
