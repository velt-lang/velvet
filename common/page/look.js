// common: the tree of a page in the one normal form (../README.md), as lines; and the steps that a script in the page can do. Runs in the page.

globalThis.common = (() => {
  const FIRST = ["type", "value", "checked", "disabled", "hidden", "href", "title", "style"];
  const LEFT_OUT = new Set(["id", "class", "name", "model", ...FIRST]);
  const ticked = (e) => e.localName === "input" && (e.type === "checkbox" || e.type === "radio");

  function attributes(e) {
    const is = {};
    if (e.localName === "input" && e.type !== "text") is.type = e.type;
    if (ticked(e)) is.value = e.getAttribute("value");
    else if (["input", "textarea", "select"].includes(e.localName)) is.value = e.value;
    else is.value = e.getAttribute("value");
    if (ticked(e)) is.checked = e.checked;
    // (Of several that a select lets one choose, each says itself whether it is: the select's value is only the first of them.)
    else if (e.localName === "option" && e.closest("select")?.multiple) is.checked = e.selected;
    is.disabled = e.disabled === true;
    is.hidden = e.hidden === true;
    is.href = e.getAttribute("href");
    is.title = e.getAttribute("title");
    is.style = e.style?.cssText.replace(/;$/, "") || null;
    const more = e.getAttributeNames().filter((n) => !LEFT_OUT.has(n) && !n.startsWith("data-")).sort();
    // What only a form sends and nobody sees.
    for (const n of more) if (!(n === "selected" || (n === "type" && e.localName === "button"))) is[n] = e.getAttribute(n);
    const words = Object.entries(is).filter(([, v]) => v !== null && v !== undefined && v !== false);
    return words.length === 0 ? "" : ` [${words.map(([n, v]) => (v === true ? n : `${n}=${JSON.stringify(v)}`)).join(" ")}]`;
  }

  /** What stands in `parent`, with what a translator wrapped (`<font>`, which no app has) taken for what is in it. */
  function shown(parent) {
    return [...parent.childNodes].flatMap((n) => (n.localName === "font" ? shown(n) : [n]));
  }

  function lines(parent, indent, out) {
    let text = "";
    const flush = () => {
      if (text !== "") out.push(indent + JSON.stringify(text));
      text = "";
    };
    for (const n of shown(parent)) {
      if (n.nodeType === 3) text += n.data;
      else if (n.nodeType === 1) {
        flush();
        // (An element in an `<svg>` that isn't SVG's looks the same here, and nobody sees it in a page.)
        const head = indent + (n.closest("svg") !== null && n.namespaceURI !== "http://www.w3.org/2000/svg" ? "html:" : "") + n.localName + (n.id ? `#${n.id}` : "") + [...n.classList].map((c) => `.${c}`).join("") + attributes(n);
        const inner = [];
        if (n.localName !== "textarea") lines(n, `${indent}  `, inner);
        if (inner.length === 1 && inner[0].trimStart().startsWith('"')) out.push(`${head} ${inner[0].trimStart()}`);
        else out.push(head, ...inner);
      }
    }
    flush();
    return out;
  }

  const root = () => document.getElementById("app");
  const find = (id) => {
    const e = document.getElementById(id);
    if (e === null) throw new Error(`there is no #${id}`);
    return e;
  };
  /** One step as a script can do it: for those that come so quickly that nothing is shown between them. */
  function act({ verb, id, text }) {
    if (verb === "press") return find(id).click();
    if (verb === "enter") return find(id).form.requestSubmit();
    if (verb === "leave") return find(id).blur();
    const e = find(id);
    e.focus();
    const option = e.multiple && e.localName === "select" ? [...e.options].find((o) => o.value === text) : null;
    if (option) option.selected = !option.selected;
    else e.value = text;
    if (verb === "type") e.dispatchEvent(new InputEvent("input", { bubbles: true }));
    else {
      e.dispatchEvent(new Event("input", { bubbles: true }));
      e.dispatchEvent(new Event("change", { bubbles: true }));
    }
  }
  let marked = null, before = [];
  return {
    act,
    /** Resolves once the script at `src` has run. */
    script: (src) => new Promise((done, failed) => {
      const e = document.createElement("script");
      Object.assign(e, { src, onload: () => done(), onerror: failed });
      document.head.append(e);
    }),
    look: () => lines(root(), "", []),
    mark: (id) => { marked = find(id); },
    kept: (id) => marked === find(id),
    /** Notes the server's elements, and later says how many of them are gone. */
    note: () => { before = [...root().querySelectorAll("*")]; },
    lost: () => before.filter((e) => !e.isConnected).length,
    /** Where to press #id with the mouse. */
    where(id) {
      const e = find(id);
      e.scrollIntoView({ block: "center" });
      const { x, y, width, height } = e.getBoundingClientRect();
      const at = { x: x + width / 2, y: y + height / 2 }, hit = document.elementFromPoint(at.x, at.y);
      return hit !== null && (hit === e || e.contains(hit)) ? at : null;
    },
    /** #id with the focus and all of its text chosen. */
    choose(id) {
      const e = find(id);
      e.focus();
      e.select();
    },
  };
})();
