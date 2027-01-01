/** @jsxImportSource velvet/web/page */
// For both checkers. A file that is a page's alone: a component that wants the page itself is a tag in it, beside those for a page and a server.
import { carried, component } from "velvet/web/page";
import { Both } from "./small";

const Root = component<{ id: number }>(
  ({ root, props }) => () => <b title={root.tagName}>{props.id}</b>,
);

/** What the server carried for this page, read where the page starts. */
export const was: string | null = carried("page");

export const Page = component(
  () => () => (
    <main>
      <Root id={1} />
      {[1, 2].map((id) => (
        <Root key={id} id={id} />
      ))}
      <Both name="both" />
    </main>
  ),
);
