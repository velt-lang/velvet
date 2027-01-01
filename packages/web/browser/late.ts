// What a server wrote for a late part, once the page has it: found and taken away.

/** `document.currentScript`, whatever in the page has that name. */
let running: ((this: Document) => Element | null) | undefined;

/**
 * The server's template is the nearest one before the script that says so; what something else put between the two is not ours. (Found by its place, not by
 * an id: a page has ids and names of its own.)
 */
export function gone(id: string | number): void {
  running ??= Object.getOwnPropertyDescriptor(Document.prototype, "currentScript")!.get!;
  let wrote = id === "" ? null : running.call(document);
  while (wrote && (wrote = wrote.previousElementSibling) && wrote.localName !== "template");
  wrote?.remove();
}
