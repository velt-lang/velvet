// cabins: a cabin's pictures: three beside each other on a wide screen, one after the other under a finger on a phone, and all of them large when one is pressed.

import { component } from "velvet/web";
import { acts } from "../acts";
import type { Picture } from "../lines";
import { Shown } from "./picture";

export const Gallery = component<{ name: string; pictures: readonly Picture[] }>((
  { props, signal, inject },
) => {
  const { slideTo, slideOf } = inject(acts);
  const open = signal(false);
  const at = signal(0);
  const show = (n: number): void => {
    at.value = Math.max(0, Math.min(props.pictures.length - 1, n));
    slideTo("slides", at.value);
  };
  return () => (
    <>
      <div class="views">
        {props.pictures.map((picture, n) => (
          <button
            key={picture.file}
            type="button"
            aria-label={`${picture.seen}. Show it large`}
            onClick={() => {
              open.value = true;
              // (The dialog has no size before it is shown.)
              setTimeout(() => show(n), 0);
            }}
          >
            <Shown
              of={picture}
              sizes={n === 0 ? "(max-width: 40rem) 100vw, 62vw" : "(max-width: 40rem) 100vw, 31vw"}
              first={n === 0}
              named={false}
            />
          </button>
        ))}
        <span class="all" aria-hidden="true">
          All {props.pictures.length} pictures
        </span>
      </div>
      <dialog
        class="large"
        modal
        open={open.value}
        aria-label={`Pictures of ${props.name}`}
        onClose={() => {
          open.value = false;
        }}
        onKeyDown={(e) => {
          const by = e.key === "ArrowRight" ? 1 : e.key === "ArrowLeft" ? -1 : 0;
          if (by !== 0) {
            // (Or the browser would scroll the row by itself as well.)
            e.preventDefault();
            show(at.value + by);
          }
        }}
      >
        <ul
          id="slides"
          onScroll={() => {
            at.value = slideOf("slides");
          }}
        >
          {props.pictures.map((picture) => (
            <li key={picture.file}>
              <figure>
                <Shown of={picture} sizes="100vw" />
                <figcaption>{picture.seen}</figcaption>
              </figure>
            </li>
          ))}
        </ul>
        <div class="steer">
          <button
            type="button"
            aria-label="The one before"
            disabled={at.value === 0}
            onClick={() => show(at.value - 1)}
          >
            ←
          </button>
          <span role="status">
            {at.value + 1} of {props.pictures.length}
          </span>
          <button
            type="button"
            aria-label="The next one"
            disabled={at.value === props.pictures.length - 1}
            onClick={() => show(at.value + 1)}
          >
            →
          </button>
          <button
            type="button"
            class="shut"
            onClick={() => {
              open.value = false;
            }}
          >
            Close
          </button>
        </div>
      </dialog>
    </>
  );
});
