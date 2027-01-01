/** @jsxImportSource velvet/web */
// For both checkers. A component for a page and a server, in a file of its own with the tags of both: page-source.tsx shows it.
import { component } from "velvet/web";

export const Both = component<{ name: string }>(({ props }) => () => <i>{props.name}</i>);
/** One that needs no props: an app. */
export const Whole = component(() => () => <Both name="whole" />);
