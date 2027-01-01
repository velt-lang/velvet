// velvet/router for a page. What stands in src/*.ts is one source for Velt and for the page's script.

export { Field, flag, number, oneOf, text, texts } from "../src/field";
export type { QueryOf, SomeOf } from "../src/field";
export { History, MemoryHistory } from "../src/history";
export { Place, Route, route } from "../src/route";
export type { At, FixedRoute, PageProps, Params, PathWithMoreThanFourParams, RouteOf, RouteWith } from "../src/route";
export { layout, moved, page, Pages, pages } from "./pages";
export type { Answer, Entry, Guard, LayoutOptions, LayoutProps, PageOptions, PagesOptions, Shows } from "./pages";
export { router, RouterView } from "./router";
export type { LinkProps, Move, Router, RouterProviderProps, Way } from "./router";
