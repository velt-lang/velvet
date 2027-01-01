/** @jsxImportSource velvet/web */
// For both checkers: `role` is one of ARIA's roles, and an `aria-…` has the values that ARIA gives it: a truth, a word, a number, a text.
import { component } from "velvet/web";

export const Read = component(({ signal }) => {
  const open = signal(false);
  const more: Record<string, boolean> = { "aria-busy": open.value };
  return () => (
    <main aria-label="Books" aria-busy={open.value} aria-live="polite" aria-atomic="true">
      <div role="tablist" aria-orientation="horizontal" aria-owns="one two">
        <button
          role="tab"
          id="one"
          aria-selected={!open.value}
          aria-controls="shelf"
          aria-pressed="mixed"
        >
          One
        </button>
        <button
          role="tab"
          id="two"
          aria-expanded={open.value}
          aria-haspopup="menu"
          aria-current="page"
        >
          Two
        </button>
      </div>
      <div
        role="tabpanel"
        id="shelf"
        aria-labelledby="one"
        aria-hidden={open.value ? "true" : undefined}
        {...more}
      >
        <h2 aria-level={2}>Shelf</h2>
        <div
          role="slider"
          aria-valuemin={0}
          aria-valuemax={10}
          aria-valuenow={3}
          aria-valuetext="three"
          tabindex={0}
        />
        <input
          aria-invalid="spelling"
          aria-errormessage="wrong"
          aria-required
          aria-autocomplete="list"
          aria-describedby="wrong"
        />
        <ul role="tree" aria-multiselectable={false}>
          <li
            role="treeitem"
            aria-posinset={1}
            aria-setsize={3}
            aria-checked="mixed"
            aria-x-of-ours="open"
          >
            a
          </li>
        </ul>
        <table aria-rowcount={100} aria-colcount={4}>
          <tbody>
            <tr aria-rowindex={7}>
              <th aria-sort="ascending" aria-colindex={2}>
                b
              </th>
            </tr>
          </tbody>
        </table>
      </div>
      <svg role="img" aria-label="A kite" aria-hidden="false">
        <circle role="presentation" />
      </svg>
    </main>
  );
});
