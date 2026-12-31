import { component } from "velvet";
import type { Define } from "velvet";
import { ServerOut } from "velvet/web/ssr";
import { jsxWritten } from "velvet/web/ssr/jsx-runtime";

export type Book = { id: number; title: string; author: string; likes: number };

const Row = component<{ book: Book }>(({ props, signal }) => {
  const likes = signal(props.book.likes);
  return (o) => {
    const out = o as ServerOut;
    if (out.open === 0) { out.html.append("<li class=\"book\"><a"); } else { out.markup("x"); }
    out.textAttribute("href", `/books/${props.book.id}`);
    if (out.open === 0) { out.html.append(">"); } else { out.markup("x"); }
    out.text(props.book.title);
    if (out.open === 0) { out.html.append("</a><span class=\"author\">"); } else { out.markup("x"); }
    out.text(props.book.author);
    if (out.open === 0) { out.html.append("</span><button>"); } else { out.markup("x"); }
    out.html.appendNumber(likes.value);
    if (out.open === 0) { out.html.append("</button>"); } else { out.markup("x"); }
    if (likes.value > 90) {
      if (out.open === 0) { out.html.append("<b>Many</b>"); } else { out.markup("x"); }
    }
    if (out.open === 0) { out.html.append("</li>"); } else { out.markup("x"); }
  };
});

export const List = component<{ books: Book[] }>(({ props }) => (o) => {
  const out = o as ServerOut;
  out.html.append("<main><h1>");
  out.html.appendNumber(props.books.length);
  out.html.append(" books</h1><ul>");
  props.books.forEach((b) => Row({ book: b }, out));
  out.html.append("</ul></main>");
});

const Card = component<{ title: string } & Define.Slot<"default">>(({ props, slots }) => (o) => {
  const out = o as ServerOut;
  if (out.open === 0) { out.html.append("<section class=\"card\"><h2>"); } else { out.markup("x"); }
  out.text(props.title);
  if (out.open === 0) { out.html.append("</h2><div>"); } else { out.markup("x"); }
  out.child(slots.default?.());
  if (out.open === 0) { out.html.append("</div></section>"); } else { out.markup("x"); }
});

export const Small = component<{ title: string; texts: string[] }>(({ props }) => (o) => {
  const out = o as ServerOut;
  out.html.append("<main><h1>");
  out.text(props.title);
  out.html.append("</h1>");
  props.texts.forEach((t) => Card({
    title: props.title,
    children: jsxWritten((out) => {
      if (out.open === 0) { out.html.append("<p>"); } else { out.markup("x"); }
      out.text(t);
      if (out.open === 0) { out.html.append("</p>"); } else { out.markup("x"); }
    }),
  }, out));
  out.html.append("</main>");
});

export const Level = component<{ depth: number }>(({ props }) => (o) => {
  const out = o as ServerOut;
  if (out.open === 0) { out.html.append("<div class=\"level\">"); } else { out.markup("x"); }
  if (props.depth === 0) {
    out.text("leaf");
  } else {
    [0, 1, 2].forEach((i) => Level({ depth: props.depth - 1 }, out));
  }
  if (out.open === 0) { out.html.append("</div>"); } else { out.markup("x"); }
});
