// "velvet/web/page" for tsc: the core's names, and a page's own component.
export * from "./index";
export { webComponent as component } from "./index";
/**
 * The text that code on the server carried under `key` (`Last.carry`); null: none. It is what was true when the page was written, so it is read where a page
 * starts; what has to be fresh is `useData`'s.
 */
export declare function carried(key: string): string | null;
