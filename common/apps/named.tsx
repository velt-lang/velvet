// Common app: what stands between the tags is the slot "default"; one may give that by name too.

import { component } from "velvet";
import type { Define } from "velvet";

const Frame = component<{ id: string } & Define.Slot<"default">>(({ props, slots }) => () => (
  <div id={props.id}>{slots.default?.() ?? "nothing"}</div>
));

export const App = component(({ signal }) => {
  const named = signal(true);
  return () => (
    <main>
      <Frame id="between">between</Frame>
      <Frame id="name" slots={{ default: () => "by name" }} />
      <Frame id="both" slots={named.value ? { default: () => "by name" } : {}}>
        between
      </Frame>
      <button id="turn" onClick={() => { named.value = !named.value; }}>Turn</button>
    </main>
  );
});
