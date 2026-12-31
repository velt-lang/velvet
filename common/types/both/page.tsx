import { Define, numberOrNull, numeric } from "velvet/core";
import { component } from "velvet/web/page";
import { Frame, Link } from "common-link";
import { List } from "./list";

const Field = component<Define.Model<string>>(({ props }) => () => <input model={props.model} title={props.model.value} />);

export const App = component(({ signal, root, onMounted, useData }) => {
  const year = signal(1969);
  const maybe = signal<number | null>(null);
  const form = signal({ name: "", news: true });
  const ticks = signal(["tea"]);
  const more: Record<string, string> = { "data-x": "1" };
  const late = useData(() => ["reviews", year.value], async () => ["good"], { late: true });
  onMounted(() => root.focus());
  return () => (
    <main>
      <List books={[{ id: 1, title: "Kindred" }]} slots={{ row: (b) => <b>{b.title}</b> }}>
        <p>end <Link to="/books" label="Books" /></p>
        <Frame title="a" slots={{ row: (n) => <u>{n * 10}</u> }}><em>one</em> two</Frame>
        {/* @ts-expect-error: the slot's value is a number */}
        <Frame title="a" slots={{ row: (n: string) => n }} />
      </List>
      <input model={numeric(year)} onInput={(e) => { form.name = e.currentTarget.value; }} />
      <input model={() => form.name} />
      <Field model={() => form.name} />
      <Field model={numeric(year)} />
      <input model={numberOrNull(maybe)} />
      {/* @ts-expect-error: an empty field could mean null or nothing: numberOrNull says it */}
      <input model={maybe} />
      <input type="checkbox" model={() => form.news} />
      {late.match({ pending: () => <p>…</p>, ready: (all) => <p>{all.length}</p> })}
      <section {...more}><h2>Ticks</h2><input type="checkbox" value="tea" model={ticks} /><input type="number" model={year} /></section>
      {/* @ts-expect-error: no such slot */}
      <List books={[]} slots={{ rows: () => "x" }} />
      {/* @ts-expect-error: a book is missing its title */}
      <List books={[{ id: 1 }]} />
      {/* @ts-expect-error: a page has no such tag */}
      <view />
    </main>
  );
});
