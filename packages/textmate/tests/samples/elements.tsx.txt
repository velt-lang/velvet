import { signal } from "x";

function List<T extends object>({ items, children: c = null }: Props<T>) {
  const small = items.length < 3 && items.length > 1;
  return (
    <>
      {/* a comment, </div> and all */}
      <ul class={`list ${small ? "small" : ""}`} data-n={1} {...rest} hidden aria-label='it&apos;s "it"'>
        {items.map((item) => <li key={item.id}>{item.name} &amp; &#x20; text's {"}"}</li>)}
      </ul>
      <Name.Space:part<string> on:click={async (e) => { if (a < b) { await go(`${e}`); } }} />
      text with // no comment, and /* none */ either
      <style>{`
        .a > .b { color: red }
      `}</style>
      <input value={x as string}
        // a comment between attributes
        disabled
      />
    </>
  );
}
const generic = <T,>(x: T) => <p>{x}</p>;
const cast = a < b > (c);
const el = cond ? <a href="x">y</a> : <b></b>;
