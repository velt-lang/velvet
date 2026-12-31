// Common app: props that change, defaults, functions as props, all of them passed on; and what the setup took out stays as it was.

import { component } from "velvet";
import { say } from "./said";

type LabelProps = { id: string; text: string; size?: number; onPick?: (text: string) => void };

const Label = component<LabelProps>(({ props, computed }) => {
  const first = props.text;
  const long = computed(() => props.text.length > 3);
  return () => {
    say(`label ${props.id}`);
    return (
      <p id={props.id}>
        {props.text} {props.size ?? 1} {long.value ? "long" : "short"} (was {first})
        <button id={`pick-${props.id}`} onClick={() => props.onPick?.(props.text)}>Pick</button>
      </p>
    );
  };
});

/** Passes on whatever it is given. */
const Outer = component<LabelProps>(({ props }) => () => <Label {...props} />);

/** A component without a setup is a function. */
function Plain(props: { n: number }) {
  return <i id="plain">{props.n}</i>;
}

export const App = component(({ signal }) => {
  const text = signal("one");
  const size = signal<number | undefined>(undefined);
  const picked = signal("");
  const other = signal(0);
  const pick = (t: string) => {
    picked.value = `${t} at ${other.value}`;
  };
  // One that isn't there at all, which is another thing than one that is undefined.
  const some = (): { size?: number } => (size.value === undefined ? {} : { size: size.value });
  return () => (
    <main>
      <Label id="a" text={text.value} size={size.value} onPick={pick} />
      <Label id="b" text="fixed" onPick={(t) => { picked.value = `${t} at ${other.value} too`; }} />
      <Outer id="c" text={text.value} size={7} />
      <Label id="d" text="some" {...some()} />
      <Plain n={other.value} />
      <p id="picked">{picked.value}</p>
      <button id="text" onClick={() => { text.value = text.value === "one" ? "three" : "one"; }}>Text</button>
      <button id="size" onClick={() => { size.value = size.value === undefined ? 5 : undefined; }}>Size</button>
      <button id="other" onClick={() => { other.value += 1; }}>Other</button>
    </main>
  );
});
