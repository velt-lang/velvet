// web: what a browser gives to screen readers, its own tree of the page (the protocol's `Accessibility.getFullAXTree`), as lines: each a role, a name and
// what else is said, what is in it further in. For test.mjs (`Runner.heard`) and app-test.mjs.

/** Said of nearly everything, or how the browser came to it. */
const QUIET = new Set(["focusable", "editable", "settable", "root", "multiline", "readonly", "required", "invalid", "hasPopup", "level", "valuemin", "valuemax",
  "autocomplete", "orientation", "multiselectable", "live", "atomic", "relevant", "url", "busy"]);

/** `nodes`: the answer's. Boxes without a meaning are left out, and what is in them moves up; letters are told by who has them. */
export function linesOf(nodes) {
  const all = new Map(nodes.map((node) => [node.nodeId, node]));
  const lines = [];
  const go = (node, depth) => {
    const role = node.role?.value;
    if (role === "InlineTextBox") return;
    const plain = node.ignored || ["generic", "none", "RootWebArea", "StaticText"].includes(role);
    const told = !plain || (role === "StaticText" && !node.ignored);
    if (told) {
      const more = (node.properties ?? []).flatMap(({ name, value: { value } }) => {
        if (value === undefined || value === "" || (QUIET.has(name) && (value === false || value === "false" || value === 0 || value === "off" || name === "focusable" || name === "atomic" || name === "relevant"))) return [];
        return [value === true || value === "true" ? name : `${name} ${value}`];
      });
      const value = node.value?.value ?? "";
      const description = node.description?.value ?? "";
      lines.push(["  ".repeat(depth) + (role === "StaticText" ? "text" : role), JSON.stringify(node.name?.value ?? ""), value === "" ? "" : `value ${JSON.stringify(value)}`,
        description === "" ? "" : `described ${JSON.stringify(description)}`, ...more.toSorted()].filter((word) => word !== "").join(" "));
    }
    for (const id of node.childIds ?? []) if (all.has(id)) go(all.get(id), told ? depth + 1 : depth);
  };
  if (nodes.length > 0) go(nodes[0], 0);
  return lines;
}
