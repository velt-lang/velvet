// A page's component for tsc: what compiles and what must not. The lines are src/books.velt, the same file that the server has.
import { component } from "velvet/web";
import { InputError, useForm } from "velvet/rpc";
import { add, book, books, remove } from "../../../../target/common/rpc/books";

export const Page = component<{ id: number }>(({ props, signal, inject, useData }) => {
  const all = useData(() => ["books"], () => books());
  const one = useData(() => ["book", props.id], ({ signal }) => book(props.id, { signal }));
  const adding = useForm(add, { signal, inject });
  const said = signal("");
  // @ts-expect-error: `year` is missing
  const less = () => add({ title: "Kindred" });
  // @ts-expect-error: it takes a number
  const none = () => book();
  // @ts-expect-error: no such field
  const other = () => adding.issue("titel");
  // @ts-expect-error: not for a form
  const removing = () => useForm(remove, { signal, inject });
  const press = async () => {
    try {
      said.value = String(await remove(props.id));
    } catch (e) {
      said.value = e instanceof InputError ? e.issues.map((i) => i.says).join() : "";
    }
  };
  return () => (
    <main>
      {all.value?.map((b) => <p key={b.id}>{b.title}</p>)}
      <button onClick={press}>{one.value?.title} {said.value} {typeof less + typeof none + typeof other + typeof removing}</button>
      <form {...adding.form}>
        <input {...adding.field("title")} /> {adding.issue("title")}
        <input {...adding.field("year")} type="number" />
        <button disabled={adding.pending}>Add</button> {adding.error?.message} {adding.result?.title}
      </form>
    </main>
  );
});
