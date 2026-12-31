// A file for a page and a server has nothing of one alone.
import { component } from "velvet/web";

// @ts-expect-error: the page's root
export const Root = component(({ root }) => () => <p>{root}</p>);
// @ts-expect-error: the server's request
export const Asks = component(({ request }) => () => <p>{request}</p>);
