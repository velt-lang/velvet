// Common app: a load whose answer has in it what JSON has no word for. Whoever asked for it, what it is stays what it is.

import { component } from "velvet";

type Parcel = {
  name: string;
  at: Date;
  tags: Set<string>;
  counts: Map<string, Date[]>;
  grams: bigint;
  seal: Uint8Array;
  note?: string;
  notes: (string | undefined)[];
  // By any name.
  plain: Record<string, string>;
  named: Record<string, Map<string, Set<bigint>>>;
};

const parcel = async (): Promise<Parcel> => ({
  name: "</script><b>Books</b>",
  at: new Date(Date.UTC(2026, 11, 31, 23, 30)),
  tags: new Set(["old", "heavy"]),
  counts: new Map([["seen", [new Date(0), new Date(1000)]]]),
  grams: BigInt("12345678901234567890"),
  seal: new Uint8Array([1, 255]),
  notes: [undefined, "<!--"],
  plain: Object.fromEntries([["__proto__", "x"], ["b\"__proto__", "{\"__proto__\":"]]),
  named: Object.fromEntries(["__proto__", "a\"__proto__"].map((name) => [name, new Map([[name, new Set([BigInt(7)])]])])),
});

/** Two of them ask for the same. */
const Label = component<{ of: string }>(({ props, signal, useData }) => {
  const sent = useData(() => "__proto__", parcel);
  const open = signal(false);
  return () => (
    <section id={props.of}>
      {sent.match({
        pending: () => <p>Loading</p>,
        ready: (p) => (
          <ul>
            <li>{p.name}</li>
            <li>{p.at.toISOString()}</li>
            <li>{p.tags.has("heavy") ? "heavy" : "light"} {p.tags.size}</li>
            <li>{`${p.grams + BigInt(1)}`}</li>
            <li>{p.seal[1]}</li>
            <li>{Object.keys(p.named).map((name) => `${name} ${p.named[name].get(name)?.has(BigInt(7)) ?? "none"}`).join()}</li>
            <li>{p.notes.map((n) => n ?? "none").join()}</li>
            <li>{Object.keys(p.plain).map((name) => `${name}: ${p.plain[name]}`).join(", ")}</li>
            {open.value && <li>{(p.counts.get("seen") ?? []).map((at) => `${at.getTime()}`).join(" ")} {p.note ?? "no note"}</li>}
          </ul>
        ),
      })}
      <button id={`${props.of}-more`} onClick={() => { open.value = true; }}>More</button>
    </section>
  );
});

export const App = component(() => () => (
  <main>
    <Label of="one" />
    <Label of="two" />
  </main>
));
