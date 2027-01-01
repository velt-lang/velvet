// velvet/router for a page. What stands in src/*.ts is one source for Velt and for the page's script.

export { Field, flag, number, oneOf, text, texts } from "../src/field";
export type { QueryOf, SomeOf } from "../src/field";
export { History, MemoryHistory } from "../src/history";
export { Place, Route, route } from "../src/route";
export type { At, FixedRoute, PageProps, Params, PathWithMoreThanFourParams, RouteOf, RouteWith } from "../src/route";
export { layout, moved, page, pages } from "./pages";
export type { Comes, Entry, LayoutOptions, LayoutProps, PageOptions, Pages, PagesOptions, Shows } from "./pages";
export type { Answer, Guard, Move, Way } from "../src/guard";
export { Router, router } from "../src/router";
export { RouterView } from "./view";
export type { LinkProps, RouterProviderProps } from "./view";
