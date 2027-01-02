// cabins: one trip: thanks, when it was booked just now, what was booked, and a way to give it back.

import { router } from "velvet/router";
import type { PageProps } from "velvet/router";
import { useForm } from "velvet/rpc";
import { component } from "velvet/web";
import { Link } from "velvet/web/router";
import { ahead } from "../ahead";
import { nightsOf, said, today } from "../days";
import { trips } from "../lines";
import type { Trip } from "../lines";
import { cabin, trip, trips as mine } from "../routes";
import { nightsSaid } from "./calendar";
import { Shown } from "./picture";

/** Giving a trip back: asked once more, in a `<details>` that opens without any script. */
const Cancel = component<{ of: Trip }>((c) => {
  const { props } = c;
  const giving = useForm(c, trips.cancel, { first: { trip: props.of.id } });
  return () => (
    <details class="give">
      <summary>Cancel this trip</summary>
      <form {...giving.form}>
        <input type="hidden" name="trip" value={`${props.of.id}`} />
        <p>The nights are free for others at once, and you pay nothing.</p>
        <button class="press" disabled={giving.pending}>
          Yes, cancel it
        </button>
        <p class="wrong" role="alert">
          {giving.error?.message ?? ""}
        </p>
      </form>
    </details>
  );
});

export const One = component<PageProps<typeof trip>>(({ props, useData, inject }) => {
  const here = inject(router);
  const soon = inject(ahead);
  // (What is no number is no trip of anybody's.)
  const id = Number(props.params.id);
  const found = useData(["trip", props.params.id], () => trips.one(Number.isInteger(id) ? id : 0));
  // (Its picture is the cabin's, which is asked for when the trip says which one it is.)
  const where = useData(
    () => (found.value === undefined ? null : ["cabin", found.value.cabin]),
    () => soon.one(found.value?.cabin ?? ""),
  );
  const heading = (of: Trip): string =>
    of.cancelled ? "Cancelled" : props.query.thanks ? "It is yours" : of.name;
  const words = (of: Trip): string =>
    of.cancelled
      ? "Somebody else may have these nights now. We hope you find others."
      : props.query.thanks
        ? "Thank you. The key hangs beside the door from three o'clock, and there is wood for the first evening."
        : "The key hangs beside the door from three o'clock.";
  const written = (of: Trip) => (
    <main class="trip wide">
      <figure>
        {where.value !== undefined && (
          <Shown of={where.value.picture} sizes="(max-width: 60rem) 100vw, 60vw" first />
        )}
      </figure>
      <header>
        <h1>{heading(of)}</h1>
        <p>{words(of)}</p>
      </header>
      <dl class="facts">
        <div>
          <dt>{of.place}</dt>
          <dd>
            <Link to={cabin.to({ slug: of.cabin })}>{of.name}</Link>
          </dd>
        </div>
        <div>
          <dt>arrive</dt>
          <dd>{said(of.from)}</dd>
        </div>
        <div>
          <dt>leave</dt>
          <dd>{said(of.to)}</dd>
        </div>
        <div>
          <dt>{of.guests === 1 ? "guest" : "guests"}</dt>
          <dd>{of.guests}</dd>
        </div>
        <div>
          <dt>{nightsSaid(nightsOf(of.from, of.to)).toLowerCase()}</dt>
          <dd>€{of.euros}</dd>
        </div>
      </dl>
      <Link class="more" to={mine.to()}>
        All your trips
      </Link>
      {!of.cancelled && of.from > today() && <Cancel of={of} />}
    </main>
  );
  return () => found.value !== undefined ? (written(found.value)) : found.error === null ? (
    <main class="trip wide" aria-busy="true" />
  ) : (
    <>{here.missing()}</>
  );
});
