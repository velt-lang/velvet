// common: three pages to be written by a server and counted: a list, a small page, a deep tree of components that only nest. hand.velt has the same.

import { component } from "velvet";
import type { Define } from "velvet";

export type Book = { id: number; title: string; author: string; likes: number };

const Row = component<{ book: Book }>(({ props, signal }) => {
  const likes = signal(props.book.likes);
  return () => (
    <li class="book">
      <a href={`/books/${props.book.id}`}>{props.book.title}</a>
      <span class="author">{props.book.author}</span>
      <button onClick={() => { likes.value += 1; }}>{likes.value}</button>
      {likes.value > 90 && <b>Many</b>}
    </li>
  );
});

export const List = component<{ books: Book[] }>(({ props }) => () => (
  <main>
    <h1>{props.books.length} books</h1>
    <ul>{props.books.map((b) => <Row key={b.id} book={b} />)}</ul>
  </main>
));

const Card = component<{ title: string } & Define.Slot<"default">>(({ props, slots }) => () => (
  <section class="card">
    <h2>{props.title}</h2>
    <div>{slots.default?.()}</div>
  </section>
));

export const Small = component<{ title: string; texts: string[] }>(({ props }) => () => (
  <main>
    <h1>{props.title}</h1>
    {props.texts.map((t) => (
      <Card key={t} title={props.title}>
        <p>{t}</p>
      </Card>
    ))}
  </main>
));

export const Level = component<{ depth: number }>(({ props }) => () => (
  <div class="level">
    {props.depth === 0 ? "leaf" : [0, 1, 2].map((i) => <Level key={i} depth={props.depth - 1} />)}
  </div>
));
