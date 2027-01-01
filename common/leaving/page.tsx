// common: a page for readers that leave (main.velt serves it, run.mjs is the readers). It has a part that comes late from a load that answers only when it is
// given up, and one that answers soon; `Open` counts the loads that are under way, in the whole program.

import { component } from "velvet";

/** How many loads are under way, and how many were ever begun. (Behind a lock: requests come on several threads.) */
class Counts {
  open: i64 = 0;
  begun: i64 = 0;
}

const COUNTS = shared(new Mutex<Counts>(new Counts()));

export function counts(): [i64, i64] {
  return COUNTS.with((c): [i64, i64] => [c.open, c.begun]);
}

function begin(): void {
  COUNTS.with((c) => {
    c.open += 1;
    c.begun += 1;
  });
}

function end(): void {
  COUNTS.with((c) => {
    c.open -= 1;
  });
}

/** A load that answers when nobody wants it any more, and never before: what a database does that has hung. */
const Hangs = component<{ who: string }>(({ props, useData }) => {
  const data = useData(
    () => ["hangs", props.who],
    async ({ signal }): Promise<string> => {
      begin();
      try {
        await signal.whenAborted();
        return "given up";
      } finally {
        end();
      }
    },
    { late: true },
  );
  return () => <p id="hangs">{data.match({ pending: () => "waits", ready: (v) => v })}</p>;
});

/** A load that answers after a moment, with a text long enough to be sent in many pieces to a slow reader. */
const Soon = component<{ who: string; long: number }>(({ props, useData }) => {
  const data = useData(
    () => ["soon", props.who],
    async (): Promise<string> => {
      begin();
      try {
        await sleep(5);
        return "line of the late part. ".repeat(props.long);
      } finally {
        end();
      }
    },
    { late: true },
  );
  return () => <p id="soon">{data.match({ pending: () => "waits", ready: (v) => v })}</p>;
});

/** `hangs`: with the part that never comes by itself. `long`: how often the late text says its line. */
export const Leaving = component<{ who: string; hangs: boolean; long: number }>(
  ({ props }) => () => (
    <main>
      <h1>{props.who}</h1>
      <Soon who={props.who} long={props.long} />
      {props.hangs ? <Hangs who={props.who} /> : null}
    </main>
  ),
);
