// web: what code on the server carried for the page's script (`Last.carry`), read by its key.

import { carried } from "velvet/web/page";
import { same, test } from "./kit";

test("what was carried is read by its key, as often as it is asked, and nothing else is found there", () => {
  const page = globalThis as { __ui?: { carried?: Record<string, string> } };
  // (Null itself, and nothing that only reads like it.)
  same([carried("form") === null, carried("toString") === null], [true, true]);
  // As the server's page writes it: a table that inherits from nothing, with any text for a key.
  const table: Record<string, string> = Object.create(null);
  for (const [key, text] of [["form", '{"issues":[]}'], ["a key", ""], ["__proto__", "own"]]) table[key] = text;
  page.__ui!.carried = table;
  same([carried("form"), carried("form"), carried("a key"), carried("__proto__")], ['{"issues":[]}', '{"issues":[]}', "", "own"]);
  same([carried("none") === null, carried("toString") === null, carried("constructor") === null], [true, true, true]);
  delete page.__ui!.carried;
});
