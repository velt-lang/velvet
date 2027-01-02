// web: a second version of an app laid over the first on the server, while somebody has the first one open (app-test.mjs, by
// scripts/outside/pack-web.sh, for what `velt pack web` made of scripts/outside/web-app). $SECOND: the folder of the second version, which is copied
// over the one that is served; $ALONE=1: the first one's own folder is taken away then, as nobody should.
import { cpSync, readdirSync, rmSync } from "node:fs";
import { join } from "node:path";

export const below = "/words/";

export default async function versions(hand) {
  const { SECOND: second, ALONE: alone } = process.env, served = process.argv[2];
  const builds = () => readdirSync(served).filter((name) => name.startsWith("app-"));
  const read = async (words) => {
    await hand.pressHeard("button", "Read");
    return (await hand.heard(`text "${words}"`)).length > 0;
  };
  await hand.open();
  await hand.started();
  await hand.heard('button "Read"');
  hand.check("its title is a text, whatever is in it", await hand.tab.evaluate(`document.querySelector("#app").getAttribute("aria-label")`) === `Words & "more" </title>`);
  const [first] = builds();
  cpSync(second, served, { recursive: true });
  hand.check("the second version has a folder of its own", builds().length === 2);
  if (alone === "1") rmSync(join(served, first), { recursive: true });
  hand.check("the first one, still open, reads its own file", await read("the first words"));
  await hand.open();
  await hand.started();
  await hand.heard('button "Read"');
  hand.check("and who comes now has the second", await read("the second words"));
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
