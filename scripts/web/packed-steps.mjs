// web: what `velt pack web` tells a browser of an app (app-test.mjs, for the folder it made of apps/hello with `web: { scope: "/hello/", display:
// "standalone" }` in its settings): its manifest and icons, and that it starts at any address in its folder.
export const below = "/hello/";

export default async function packed(hand) {
  const { tab } = hand;
  await hand.open();
  await hand.started();
  const { url, errors, data } = await tab.send("Page.getAppManifest");
  hand.check(`the browser takes the manifest as it is: ${errors.map((e) => e.message).join("; ") || "no fault"}`, url.endsWith("/hello/app.webmanifest") && errors.length === 0);
  const { name, scope, icons } = JSON.parse(data);
  hand.check("it has the title and the folder", name === "Hello" && scope === below);
  const sizes = await tab.evaluate(`Promise.all([...${JSON.stringify(icons)}, { src: document.querySelector("link[rel=apple-touch-icon]").href, sizes: "180x180" }].map(async ({ src, sizes }) => {
    const image = new Image();
    image.src = new URL(src, document.baseURI);
    await image.decode().catch(() => {});
    return \`\${image.naturalWidth}x\${image.naturalHeight}\` === sizes;
  })).then((all) => all.length + " " + all.every(Boolean))`);
  hand.check("its icons and an iPhone's are there, each of its size", sizes === `${icons.length + 1} true`);
  const { installabilityErrors: why } = await tab.send("Page.getInstallabilityErrors");
  hand.check(`the browser would install it: ${why.map((e) => e.errorId).join(", ") || "nothing against it"}`, why.length === 0);
  // An app's settings: what is written at one address is there at another.
  const kept = (code) => hand.tab.evaluate(`import(new URL("hosts/velvet.native/web/kept.mjs", document.querySelector("script[src]").src)).then(({ default: { page } }) => {
    const program = { tell() {} };
    const { home, texts } = page({}, program);
    const key = "velvet " + home + "/steps settings";
    ${code}
  })`);
  await kept(`program.told.write(key, "written at the folder", "")`);
  for (const address of ["books/7/", "books/7?a=1#b"]) {
    await hand.open("", address);
    await hand.started();
    hand.check(`it starts at ${address} too, without a fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
    hand.check("with the settings that were written at the folder", await kept(`return new Map(texts).get(key)`) === "written at the folder");
  }
}
