// Common app: HTML that its author vouches for, in a place that waits for its data. What came late with the server's page is taken over as it stands.

import { component, trustedHtml } from "velvet";
import { ask } from "./outside";

const Post = component(({ useData }) => {
  const post = useData("post", () => ask("post"), { late: true });
  return () => (
    <section id="post">
      {post.match({
        pending: () => <p>Loading</p>,
        ready: (text) => <article id="body" html={trustedHtml(text)} />,
      })}
    </section>
  );
});

export const App = component(({ signal }) => {
  const n = signal(0);
  return () => (
    <main>
      <button id="more" onClick={() => { n.value += 1; }}>More</button>
      <p id="count">{n.value}</p>
      <Post />
    </main>
  );
});
