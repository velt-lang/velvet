// Common app: HTML inside a picture, and a filter with its steps: each element is SVG's or HTML's by the place it stands in, also where a component of its own makes it.

import { component } from "velvet";

const Note = component<{ says: string }>(({ props }) => () => <p class="note">{props.says}</p>);

export const App = component(({ signal }) => {
  const open = signal(false);
  const says = signal("a <b>");
  return () => (
    <main>
      <svg id="one" viewBox="0 0 9 9">
        <filter id="soft"><feGaussianBlur in="SourceAlpha" stdDeviation={2} />{open.value && <feFlood flood-color="red" />}</filter>
        <foreignObject id="in" width={8} height={8} filter="url(#soft)">
          <div><i>{says.value}</i></div>
          <Note says={says.value} />
          {open.value && <section><svg id="two"><rect width={1} /></svg></section>}
        </foreignObject>
        {open.value && <foreignObject id="new"><Note says="new" /></foreignObject>}
        <circle r={1} />
      </svg>
      <button id="open" onClick={() => { open.value = !open.value; says.value = "</foreignObject></svg><script>window.bad=1</script>"; }}>Open</button>
    </main>
  );
});
