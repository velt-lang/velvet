// Common app: functions on a server, called as if they stood here: a list, a change that has it asked for anew, an error that was meant for the
// caller and one that wasn't, and a stranger who may not. The same steps for a page and a window, against the same small server.

import { component } from "velvet";
import { ServerFnError } from "velvet/rpc";
import { calls } from "./lines";
import { say } from "./said";

/** What the server says of an error that nobody meant for the caller, up to the number it is noted under. */
const NOTED = "Something went wrong here. It is noted as ";

/** What a caller knows of an error. Of one that nobody meant for them that is a number for the log, which is another each time: only that it is one is shown. */
function told(e: unknown): string {
  if (!(e instanceof ServerFnError)) {
    return "no answer";
  }
  if (e.status === 500) {
    return e.message.startsWith(NOTED) && e.code === "" ? "500, noted under a number" : `500 ${e.code}: ${e.message}`;
  }
  return `${e.status} ${e.code === "" ? "-" : e.code}: ${e.message}`;
}

export const App = component(({ signal, useData }) => {
  // (Each says when it asks: a step sees who asked anew, and that nobody did who had no reason to.)
  const books = useData("books", () => {
    say("asks for the books");
    return calls.books();
  });
  // (Under another form of the same key: a change names one of them, and means both.)
  const count = useData(["books"], async () => {
    say("asks how many");
    return (await calls.books()).length;
  });
  const last = signal("nothing yet");
  const call = async (what: () => Promise<string>): Promise<void> => {
    try {
      last.value = await what();
    } catch (e) {
      last.value = told(e);
    }
  };
  return () => (
    <main>
      <p id="books">{books.match({ pending: () => "Loading", error: (e) => e.message, ready: (all) => all.join(", ") })}</p>
      <p id="count">{count.match({ pending: () => "Loading", error: (e) => e.message, ready: (n) => `${n} in all` })}</p>
      <p id="last">{last.value}</p>
      <button id="add" onClick={() => call(async () => `number ${await calls.add({ title: "Emma" })}`)}>Add</button>
      <button id="broken" onClick={() => call(() => calls.broken())}>Broken</button>
      <button id="mine" onClick={() => call(() => calls.mine())}>Mine</button>
    </main>
  );
});
