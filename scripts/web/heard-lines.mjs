// web: what a browser gives to screen readers, its own tree of the page (the protocol's `Accessibility.getFullAXTree`), as lines: each a role, a name and
// what else is said, what is in it further in. For test.mjs (`Runner.heard`) and app-test.mjs.

/** How the browser came to it, or what it says of nearly everything. */
const QUIET = new Set(["focusable", "editable", "settable", "root", "autocomplete", "atomic", "relevant", "url", "describedby", "labelledby", "valuemin", "valuemax"]);
/** Whether these are so is said also when they aren't. */
const EITHER = new Set(["checked", "expanded", "selected"]);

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
      const meant = node.properties?.find(({ name }) => name === "activedescendant")?.value.relatedNodes?.[0]?.backendDOMNodeId;
      const on = nodes.find((other) => meant && other.backendDOMNodeId === meant);
      const more = (node.properties ?? []).filter(({ name }) => !QUIET.has(name)).flatMap(({ name, value: { value } }) => {
        if (value === true || value === "true") return [name];
        if (value === false || value === "false") return EITHER.has(name) ? [`not ${name}`] : [];
        return value === undefined || value === "" || value === 0 || value === "off" ? [] : [`${name} ${value}`];
      });
      const value = node.value?.value ?? "";
      const description = node.description?.value ?? "";
      lines.push(["  ".repeat(depth) + (role === "StaticText" ? "text" : role), JSON.stringify(node.name?.value ?? ""), value === "" ? "" : `value ${JSON.stringify(value)}`,
        description === "" ? "" : `described ${JSON.stringify(description)}`, ...more.toSorted(), on ? `on ${on.role?.value} ${JSON.stringify(on.name?.value)}` : ""].filter((word) => word !== "").join(" "));
    }
    for (const id of node.childIds ?? []) if (all.has(id)) go(all.get(id), told ? depth + 1 : depth);
  };
  if (nodes.length > 0) go(nodes[0], 0);
  return lines;
}
