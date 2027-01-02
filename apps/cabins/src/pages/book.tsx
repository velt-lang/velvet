// cabins: booking in two steps, the stay and then who comes. Both are this one page, and which of them is shown stands in its address, as the stay does: so the
// browser's "back" leads from the second to the first, and without the page's script each step is a form that the browser sends by itself.

import { router } from "velvet/router";
import type { PageProps } from "velvet/router";
import { useForm } from "velvet/rpc";
import { component } from "velvet/web";
import { Link } from "velvet/web/router";
import { ahead } from "../ahead";
import { daysOf, nightsOf, said, today } from "../days";
import { against, isTaken } from "../fits";
import type { Against, Stay } from "../fits";
import { bookingRules, cabins, trips } from "../lines";
import type { Booking, Cabin, Day, Span } from "../lines";
import { booking, cabin } from "../routes";
import { Calendar, nightsSaid } from "./calendar";
import { Line } from "./line";
import { Shown } from "./picture";
import { Sum } from "./sum";

const MET = "Somebody has one of these nights now. Choose others.";

function saysOf(wrong: readonly Against[], field: string): string | null {
  return wrong.find((one) => one.field === field)?.says ?? null;
}

/** The stay beside the form: what is booked, and what it costs. */
const Chosen = component<{ of: Cabin; from: Day; to: Day }>(
  ({ props }) => () => {
    const { of, from, to } = props;
    const nights = nightsOf(from, to);
    return (
      <aside class="chose">
        <figure>
          <Shown of={of.picture} sizes="(max-width: 60rem) 30vw, 24rem" named={false} />
        </figure>
        <div>
          <h2>{of.name}</h2>
          <p class="quiet">{of.place}</p>
          {nights > 0 && (
            <p class="nights">
              {said(from)} to {said(to)}, {nightsSaid(nights).toLowerCase()}
            </p>
          )}
        </div>
        {nights > 0 && <Sum of={of} from={from} to={to} />}
      </aside>
    );
  },
);

/** The first step. `tried`: somebody wanted to go on, and something was against it. */
const When = component<{
  of: Cabin;
  stay: Stay;
  taken: readonly Span[];
  wrong: readonly Against[];
  tried: boolean;
  change: (stay: Stay) => void;
  on: () => void;
}>(
  ({ props }) => () => {
    const { of, stay, taken, wrong, tried, change, on } = props;
    const { from, to, guests, dog } = stay;
    const days = saysOf(wrong, "from") ?? saysOf(wrong, "to");
    // (What was typed too large is said at once; that nothing is chosen yet, only when somebody goes on.)
    const many = saysOf(wrong, "guests");
    return (
      <form
        class="steps"
        method="get"
        action={`/book/${of.slug}`}
        novalidate
        onSubmit={(e) => {
          e.preventDefault();
          on();
        }}
      >
        <input type="hidden" name="who" value="1" />
        <fieldset aria-describedby="days-wrong">
          <legend>Your days</legend>
          <div class="plain two">
            <label>
              <span>Arrive</span>
              <input type="date" name="from" min={today()} value={from} />
            </label>
            <label>
              <span>Leave</span>
              <input type="date" name="to" min={today()} value={to} />
            </label>
          </div>
          <div class="ours">
            <Calendar
              from={from}
              to={to}
              taken={taken}
              months={2}
              choose={(a, b) => change({ ...stay, from: a, to: b })}
            />
          </div>
          <p class="wrong" id="days-wrong" role="status">
            {tried ? days ?? "" : ""}
          </p>
        </fieldset>
        <Line of="guests" label={`Guests, ${of.guests} at most`} says={many}>
          <input
            type="number"
            name="guests"
            min={1}
            max={of.guests}
            value={guests}
            aria-invalid={many !== null}
            aria-describedby="guests-wrong"
            onInput={(e) => change({ ...stay, guests: Number(e.currentTarget.value) })}
          />
        </Line>
        {of.dogs ? (
          <label class="tick">
            <input
              type="checkbox"
              name="dog"
              value="1"
              checked={dog}
              onChange={(e) => change({ ...stay, dog: e.currentTarget.checked })}
            />
            A dog comes along
          </label>
        ) : (
          <p class="quiet">
            {saysOf(wrong, "dog") ?? "No dogs here: the next guest may be allergic."}
          </p>
        )}
        <button class="press">Go on</button>
      </form>
    );
  },
);

export const Book = component<PageProps<typeof booking>>((c) => {
  const { props, useData, inject } = c;
  const here = inject(router);
  const soon = inject(ahead);
  const { slug } = props.params;
  const found = useData(["cabin", slug], () => soon.one(slug));
  const taken = useData(["taken", slug], () => cabins.taken(slug));
  const stay = (): Stay => {
    const { guests, dog } = props.query;
    const [from, to] = daysOf(props.query.from, props.query.to);
    return { from, to, guests, dog };
  };
  const first: Booking = { ...stay(), cabin: slug, name: "", email: "", note: "" };
  // (The form is the page's, not the second step's: who goes back to change the days finds their name again.)
  const placing = useForm(c, trips.book, {
    first,
    rules: bookingRules,
    onNext: (path) => {
      const to = here.resolve(path);
      if (to !== null) {
        here.replace(to);
      }
    },
  });
  /** To a step of this page, with a stay. */
  const goes = (now: Stay, who: boolean): void => {
    const to = booking.to({ slug }, { ...now, who });
    if (who) {
      here.push(to);
    } else {
      here.replace(to);
    }
  };
  /** The stay as the address has it now, into what is sent. */
  const take = (): void => {
    const { from, to, guests, dog } = stay();
    placing.model("from").value = from;
    placing.model("to").value = to;
    placing.model("guests").value = guests;
    placing.model("dog").value = dog;
  };
  const who = (now: Stay) => (
    <form
      class="steps"
      {...placing.form}
      onSubmit={async (e) => {
        take();
        await placing.form.onSubmit(e);
        if (placing.issue("from") !== null) {
          // (Somebody was faster: with the nights as they are now this page is at its first step again, and says so.)
          taken.refresh();
        }
      }}
    >
      <input type="hidden" name="cabin" value={slug} />
      <input type="hidden" name="from" value={now.from} />
      <input type="hidden" name="to" value={now.to} />
      <input type="hidden" name="guests" value={`${now.guests}`} />
      <input type="hidden" name="dog" value={`${now.dog}`} />
      <Line of="name" label="Your name" says={placing.shown("name")}>
        <input {...placing.field("name")} autocomplete="name" aria-describedby="name-wrong" />
      </Line>
      <Line of="email" label="Your e-mail address" says={placing.shown("email")}>
        <input
          type="email"
          {...placing.field("email")}
          autocomplete="email"
          aria-describedby="email-wrong"
        />
      </Line>
      <Line of="note" label="A word to us, if you like" says={placing.shown("note")}>
        <textarea {...placing.field("note")} rows={4} aria-describedby="note-wrong" />
      </Line>
      <p class="wrong" role="alert">
        {placing.issue("from") ?? placing.error?.message ?? ""}
      </p>
      <div class="go">
        <button class="press" disabled={placing.pending}>
          {placing.pending ? "One moment" : "Book it"}
        </button>
        <Link class="more" to={booking.to({ slug }, { ...now, who: false })}>
          Change the stay
        </Link>
      </div>
      <p class="quiet">Nothing is paid: Stillwater is made up, and so is this booking.</p>
    </form>
  );
  const written = (of: Cabin) => {
    const now = stay();
    const wrong = against(of, now);
    // (Booked just now they are taken by this very stay, for the moment until the trip's page is there.)
    const mine = placing.pending || placing.done;
    if (wrong.length === 0 && !mine && isTaken(taken.value ?? [], now.from, now.to)) {
      wrong.push({ field: "from", says: MET });
    }
    const second = props.query.who && wrong.length === 0;
    return (
      <main class="book wide">
        <header>
          <Link class="more" to={cabin.to({ slug }, { from: now.from, to: now.to, guests: 2 })}>
            {of.name}
          </Link>
          <h1>{second ? "Who is coming?" : "Your stay"}</h1>
          <p class="quiet">Step {second ? 2 : 1} of 2</p>
        </header>
        <div class="sides">
          {second ? (who(now)) : (
            <When
              of={of}
              stay={now}
              taken={taken.value ?? []}
              wrong={wrong}
              tried={props.query.who}
              change={(next) => goes(next, false)}
              on={() => goes(now, true)}
            />
          )}
          <Chosen of={of} from={now.from} to={now.to} />
        </div>
      </main>
    );
  };
  return () => found.value !== undefined ? (written(found.value)) : found.error === null ? (
    <main class="book wide" aria-busy="true" />
  ) : (
    <>{here.missing()}</>
  );
});
