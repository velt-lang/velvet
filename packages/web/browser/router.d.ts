// The names of velvet/web/router for the page's half: as src/router.velt, where they are explained.

import type { Part, Tag } from "velvet/core";
import type { LinkProps as Common, Move, RouterProviderProps } from "velvet/router";

export type LinkProps = Common & { class?: string; id?: string; title?: string };
export type ProviderProps = RouterProviderProps & { base?: string; change?: (show: () => void, move: Move) => void };
export declare const Link: (props: Tag<LinkProps>) => Part;
export declare const RouterProvider: (props: Tag<ProviderProps>) => Part;
