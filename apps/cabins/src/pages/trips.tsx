// cabins: what is somebody's own: their trips, and the cabins that they keep. A browser that nobody has signed in with has both as well.

import { useForm } from "velvet/rpc";
import { component } from "velvet/web";
import { Link } from "velvet/web/router";
import { nightsOf, saidSpan, today } from "../days";
import { cabins, hearts, people, trips } from "../lines";
import type { Trip } from "../lines";
import { all, join, signIn, trip } from "../routes";
import { nightsSaid } from "./calendar";
import { CabinCard } from "./card";

const Row = component<{ of: Trip }>(
  ({ props }) => () => {
    const { of } = props;
    return (
      <>
        <h3>
          <Link to={trip.to({ id: `${of.id}` })}>{of.name}</Link>
        </h3>
        <p>{saidSpan(of.from, of.to)}</p>
        <p class="quiet">
          {nightsSaid(nightsOf(of.from, of.to))}, €{of.euros}
        </p>
        <p class="quiet">
          {of.cancelled ? "Cancelled" : of.to <= today() ? "Been there" : of.place}
        </p>
      </>
    );
  },
);

/** Who it is, and the way out; for a stranger why it is worth a name. */
const Who = component<{}>((c) => {
  const me = c.useData("me", () => people.me());
  // (Its answer leads to a whole new document, as signing in does: nothing that this page holds of somebody is there for whoever comes next.)
  const leaving = useForm(c, people.signOut);
  return () => (me.value ?? "") === "" ? (
    <p class="known">
      These are kept in this browser.{" "}
      <Link class="more" to={signIn.to()}>
        Sign in
      </Link>{" "}
      or{" "}
      <Link class="more" to={join.to()}>
        join
      </Link>
      , and you find them in each of yours.
    </p>
  ) : (
    <form class="known" {...leaving.form}>
      <span>You are {me.value}.</span>
      <button class="more" disabled={leaving.pending}>
        Sign out
      </button>
    </form>
  );
});

const Kept = component<{}>(({ useData }) => {
  const mine = useData("hearts", () => hearts.all());
  const every = useData("cabins", () => cabins.free({ from: "", to: "" }));
  return () => {
    const kept = (every.value ?? []).filter((one) => (mine.value ?? []).includes(one.slug));
    return (
      <>
        {kept.length > 0 && (
          <section class="part">
            <h2>Kept for another time</h2>
            <div class="cards">
              {kept.map((card) => (
                <CabinCard
                  key={card.slug}
                  of={card}
                  from=""
                  to=""
                  guests={2}
                  sizes="(max-width: 40rem) 100vw, 33vw"
                />
              ))}
            </div>
          </section>
        )}
      </>
    );
  };
});

export const Mine = component<{}>(({ useData }) => {
  const found = useData("trips", () => trips.all());
  return () => {
    const list = found.value;
    return (
      <main class="mine wide">
        <header>
          <h1>My trips</h1>
          <Who />
        </header>
        {list !== undefined &&
        list.length === 0 && (
          <p class="empty">
            No trips yet.{" "}
            <Link class="more" to={all.to()}>
              Find a cabin
            </Link>
          </p>
        )}
        {found.error !== null && (
          <p class="wrong" role="alert">
            {found.error.message}
          </p>
        )}
        <ul class="trips">
          {(list ?? []).map((one) => (
            <li key={one.id} class={one.cancelled || one.to <= today() ? "over" : ""}>
              <Row of={one} />
            </li>
          ))}
        </ul>
        <Kept />
      </main>
    );
  };
});
