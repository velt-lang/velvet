// common: what a browser has to make of the page of places.tsx, place by place. `look` runs in the page: run.mjs sends its text there.

/**
 * What is wrong with the page `page` that was written for the text `given`, as a list; `shape`: the elements of the page for a harmless text. `run`: it is also loaded
 * with its scripts, in a frame, and the late parts and the data looked at.
 */
export async function look(page, given, shape, run, policy) {
  const wrong = [];
  const is = (what, ok) => void (ok || wrong.push(what));
  // (A form's name in the page hides what its document has by that name: so a document is asked through what all documents have.)
  const D = Document.prototype;
  const all = (doc, which) => D.querySelectorAll.call(doc, which), one = (doc, which) => D.querySelector.call(doc, which), byId = (doc, id) => D.getElementById.call(doc, id);
  // Half a pair of surrogates can't go over the wire: a browser reads U+FFFD for it. (The page's script has it whole all the same, as JSON writes it.)
  const whole = given, T = given.toWellFormed(), html = page.toWellFormed();
  // A parser leaves the sign 0 out of a text between tags, and elsewhere puts U+FFFD for it.
  const left = T.replaceAll("\0", ""), put = T.replaceAll("\0", "\ufffd");
  // (Side by side the end of one and the beginning of the other may make a whole sign of two halves.)
  const twice = (given + given).toWellFormed().replaceAll("\0", "");
  // (What has a spread may be given another id by it.)
  const shapeOf = (doc) => [...all(doc, "*")].map((e) => e.localName + (e.id && !["spread", "anchors"].includes(e.parentNode.id) ? `#${e.id}` : "")).join(" ");
  const small = (s) => s.replace(/[A-Z]/g, (c) => c.toLowerCase());
  /** Whether a browser would run this address, or take it for a document of its own. */
  const scheme = (address) => {
    const a = document.createElement("a");
    a.setAttribute("href", address);
    return a.protocol;
  };
  const RUN = ["javascript:", "vbscript:"];

  function places(doc, late) {
    const $ = (id) => late?.querySelector(`#${id}`) ?? byId(doc, id) ?? document.createElement("none");
    const text = (id) => $(id).textContent, attr = (id, name) => $(id).getAttribute(name), names = (id) => $(id).getAttributeNames().sort().join(" ");
    /** An address is as given, or left out when a browser would run it; `data`: those are left out too. */
    const address = (id, name, data) => {
      // (A page is given the text as it is: there a sign 0 at the beginning is taken away, and what follows is the scheme.)
      // (Firefox takes no `data:` with a line's end in it for one. The others do, so it is left out.)
      const now = attr(id, name), runs = [put, T].some((a) => RUN.includes(scheme(a)) || (data && [a, a.replace(/[\t\n\r]/g, "")].some((b) => scheme(b) === "data:")));
      is(`${id}: ${name} is ${JSON.stringify(now)}`, now === (runs ? null : put));
    };
    is("head: title", one(doc, "title")?.textContent === put);
    is("head: meta content", one(doc, "meta[name=description]")?.content === put);
    is("head: meta name", [...all(doc, "meta")].some((m) => m.content === "named" && m.name === put));
    is("text", text("text") === left && $("text").children.length === 0);
    is("beside", text("beside").trim() === `before ${left} after`.trim());
    // (Two halves of a sign that meet are a whole one.)
    is("twice", text("twice") === (whole + whole).toWellFormed().replaceAll("\0", ""));
    // (A line feed that comes first in a `<pre>` is dropped, and the server writes one more for it. After a sign 0 it is the first for the parser alone.)
    is("pre", text("pre") === (T.startsWith("\0") && left.startsWith("\n") ? left.slice(1) : left));
    is("within", text("within") === put);
    is("list", [...$("list").children].map((li) => li.textContent).join("\0") === `${left}\0${left}`);
    // (In a picture a title is read as HTML is, the rest not.)
    is("picture", $("picture").firstElementChild?.textContent === left && text("drawn") === put);
    for (const name of ["title", "class", "data-x", "aria-label"]) is(`title: ${name}`, attr("title", name) === put);
    is(`title: it has ${names("title")}`, names("title") === "aria-label class data-x id title");
    is("after", attr("after", "lang") === put && attr("after", "title") === "fine");
    address("link", "href", true);
    address("image", "src", false);
    is("image: alt", attr("image", "alt") === put);
    address("form", "action", true);
    address("sends", "formaction", true);
    for (const id of ["style", "property"]) {
      const { style } = $(id);
      is(`${id}: the others`, style.top === "1px" && style.height === "3px");
      is(`${id}: it has ${[...style]}`, [...style].every((s) => s === "top" || s === "height" || (id === "style" ? s === "color" : /^[-\w]+$/.test(T))));
    }
    // A name out of a spread: as it is, or left out; and never one that a browser runs. (`html` is none beside children.)
    const spread = $("spread").firstElementChild ?? $("none"), given = spread.getAttributeNames();
    // (`key` is JSX's own word, and no attribute; `html` is for what trustedHtml made, and left out beside children.)
    const bare = /^[^ "'<>/=\0-\x1f]+$/.test(T) && !/^on/i.test(T) && !/^srcdoc$/i.test(T) && T !== "key" && T !== "html";
    is(`spread: it has ${given}`, given.every((n) => n === "title" || (bare && n === small(T))) && given.includes(small(T)) === bare);
    is("spread: the other", spread.getAttribute("title") === (T === "title" ? "named" : "fine"));
    is("values", attr("values", "title") === put && attr("values", "lang") === put);
    address("values", "href", true);
    address("loud", "href", true);
    for (const id of ["field", "called", "radio", "box", "valued"]) is(`${id}: value`, attr(id, "value") === put);
    is("called", attr("called", "name") === put && attr("called", "placeholder") === put);
    is("area", text("area") === put);
    is("radio", $("radio").hasAttribute("checked") && $("other").hasAttribute("checked") === (T === "other") && $("box").hasAttribute("checked"));
    is("choice: its options", [...$("choice").querySelectorAll("option")].map((o) => o.id).join(" ") === "valued plain grouped");
    // (A select of one value has one chosen option, the first of that value: `valued` stands before `plain`, whose value is "other".)
    is("choice: the chosen", $("valued").hasAttribute("selected") && !$("plain").hasAttribute("selected") && !$("grouped").hasAttribute("selected"));
    is("choice: the text", text("plain") === left && attr("group", "label") === put);
    // An option without a value has its text for one, as the browser itself reads it: chosen when that is the model's text, and not otherwise. (Not with the sign 0 in it, which a browser leaves out of a text and the server does not: the first pull request of this attack says so.)
    is(`bare: its value is ${JSON.stringify($("bare").value)} and it is ${$("bare").hasAttribute("selected") ? "" : "not "}chosen`, T.includes("\0") || $("bare").hasAttribute("selected") === ($("bare").value === T));
    // (The late parts have to be in their places whatever these two are called: `late` and `failed` below say so.)
    const [anchor, named] = [...$("anchors").children];
    is("anchors", anchor?.id === put && named?.getAttribute("name") === put);
    // (Data is read back as it was: what a browser shows of it isn't asked. Half a pair of surrogates stands in JSON as an escape.)
    const says = JSON.stringify({ a: whole, b: [whole] }), parsed = (id) => { try { return JSON.stringify(JSON.parse(text(id))); } catch (e) { return `${e}`; } };
    for (const id of ["json", "linked", "drawn-json"]) is(`${id}: the data is ${parsed(id)}`, parsed(id) === says);
    is(`code: it has ${text("code")}`, text("code") === "");
    is("css: an element in it", $("css").children.length === 0);
    for (const [id, name] of [["frame", "src"], ["object", "data"], ["drawn-link", "href"]]) address(id, name, true);
    is("special", attr("special", "title") === "fine" && $("special").childNodes.length === 0);
    // (As `bare` above: chosen when its text is the model's.)
    is("late-option", text("late-option") === left && (T.includes("\0") || $("late-option").hasAttribute("selected") === ($("late-option").value === T)));
    is("multiple", $("one").hasAttribute("selected") && $("two").hasAttribute("selected"));
    is("early", text("early") === left);
    is("needed", text("needed") === left);
    is("late", text("late") === left);
    is("failed", text("failed") === left);
    for (const e of all(doc, "*")) {
      is(`<${e.localName} id="${e.id}"> has ${e.getAttributeNames()}`, e.getAttributeNames().every((n) => !n.startsWith("on") && n !== "srcdoc"));
    }
  }

  const doc = new DOMParser().parseFromString(html, "text/html");
  is(`other elements: ${shapeOf(doc)}`, shape === null || shapeOf(doc) === shape);
  // (What comes late stands in templates until a script puts it in its place.)
  const late = document.createElement("div");
  for (const t of all(doc, "template")) late.append(t.content.cloneNode(true));
  places(doc, late);
  if (!run) return { wrong, shape: shapeOf(doc) };

  const frame = document.createElement("iframe");
  const loaded = new Promise((done) => frame.addEventListener("load", done, { once: true }));
  frame.srcdoc = html;
  document.body.append(frame);
  await loaded;
  const w = frame.contentWindow, before = wrong.length;
  is("a text of it ran", w.bad === undefined);
  // (Under a policy: a script of the document without the nonce is refused, and the page's own, which have it, ran.)
  if (policy) is(`the policy: unsigned ${w.unsigned}, the page's table ${typeof w.__ui}`, w.unsigned === undefined && w.__ui !== undefined);
  places(w.document, null);
  const data = w.__ui?.data ?? {}, keys = Object.keys(data);
  const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
  const under = (name) => keys.find((k) => { try { return same(JSON.parse(k), [name, given]); } catch { return false; } });
  const parcel = data[under("needed")];
  is(`data: the keys are ${JSON.stringify(keys)}`, under("needed") !== undefined && under("late") !== undefined);
  is(`data: the needed is ${JSON.stringify(parcel)}`, parcel?.text === given && same(parcel.list, [given, given]) && same(Object.keys(parcel.named), [given]) && parcel.named[given] === given);
  is("data: what it inherits from", parcel?.named !== undefined && [w.Object.prototype, null].includes(Object.getPrototypeOf(parcel.named)) && Object.hasOwn(parcel.named, given));
  is(`data: the late is ${JSON.stringify(data[under("late")])}`, data[under("late")] === given);
  const carried = w.__ui?.carried;
  is(`carried is ${JSON.stringify(carried)}`, carried !== undefined && Object.getPrototypeOf(carried) === null && same(Object.keys(carried), [given]) && carried[given] === given);
  is("data: what failed", Object.values(w.__ui?.failed ?? {}).every((said) => said === given || said === "this could not be loaded"));
  for (let i = before; i < wrong.length; i++) wrong[i] = `with its scripts: ${wrong[i]}`;
  frame.remove();
  return { wrong, shape: shapeOf(doc) };
}
