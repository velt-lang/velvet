/** @jsxImportSource velvet/web/page */
// For both checkers. A file that is a page's alone: a component that wants the page itself is a tag in it, beside those for a page and a server.
import { component as bothComponent } from "velvet/web";
import { component } from "velvet/web/page";

const Root = component<{ id: number }>(
  ({ root, props }) => () => <b title={root.tagName}>{props.id}</b>,
);
const Both = bothComponent<{ name: string }>(({ props }) => () => <i>{props.name}</i>);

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
