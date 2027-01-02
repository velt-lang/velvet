// cabins: one cabin: its pictures, its words, when it is free and what that costs.

import { router } from "velvet/router";
import type { PageProps } from "velvet/router";
import { Unreachable } from "velvet/rpc";
import { component } from "velvet/web";
import { ahead } from "../ahead";
import { daysOf } from "../days";
import { cabins } from "../lines";
import type { Cabin, Span } from "../lines";
import { cabin } from "../routes";
import { Ask, Stay } from "./ask";
import { Calendar } from "./calendar";
import { Gallery } from "./gallery";
import { Heart } from "./heart";

export const One = component<PageProps<typeof cabin>>(({ props, useData, inject }) => {
  const here = inject(router);
  const soon = inject(ahead);
  const { slug } = props.params;
  const found = useData(["cabin", slug], () => soon.one(slug));
  const taken = useData(["taken", slug], () => cabins.taken(slug));
  const written = (of: Cabin, full: readonly Span[]) => {
    // (A link may be for more than fit: one number, for what is shown and what is sent.)
    const guests = Math.max(1, Math.min(Math.floor(props.query.guests), of.guests));
    const [from, to] = daysOf(props.query.from, props.query.to);
    return (
      <main class="cabin wide">
        <header>
          <div>
            <h1>{of.name}</h1>
            <p>{of.place}</p>
          </div>
          <Heart cabin={of.slug} name={of.name} words />
        </header>
        <Gallery name={of.name} pictures={of.pictures} />
        <div class="sides">
          <div>
            <section class="about">
              <dl class="facts">
                <div>
                  <dt>guests</dt>
                  <dd>{of.guests}</dd>
                </div>
                <div>
                  <dt>{of.beds === 1 ? "bed" : "beds"}</dt>
                  <dd>{of.beds}</dd>
                </div>
                <div>
                  <dt>{of.lake ? "from the water" : "to a lake"}</dt>
                  <dd>{of.lake ? "A few steps" : "A walk"}</dd>
                </div>
                <div>
                  <dt>dogs</dt>
                  <dd>{of.dogs ? "Welcome" : "Not here"}</dd>
                </div>
                <div>
                  <dt>{of.reviews} reviews</dt>
                  <dd>{of.stars.toFixed(1)}</dd>
                </div>
              </dl>
              {of.about.map((words) => (
                <p key={words}>{words}</p>
              ))}
            </section>
            <section>
              <h2>What is there</h2>
              <ul class="has">
                {of.has.map((thing) => (
                  <li key={thing}>{thing}</li>
                ))}
              </ul>
            </section>
            <section id="when">
              <h2>When is it free?</h2>
              <Calendar
                from={from}
                to={to}
                taken={full}
                months={2}
                choose={(a, b) => here.replace(
                  cabin.to({ slug: of.slug }, { from: a, to: b, guests }),
                )}
              />
            </section>
            <section>
              <h2>
                {of.stars.toFixed(1)} from {of.reviews} reviews
              </h2>
              <div class="said">
                {of.said.map((review) => (
                  <figure key={review.by}>
                    <blockquote>{review.says}</blockquote>
                    <figcaption>
                      {review.by}, {review.when}
                    </figcaption>
                  </figure>
                ))}
              </div>
            </section>
          </div>
          <Ask of={of} from={from} to={to} guests={guests} />
        </div>
        <Stay of={of} from={from} to={to} guests={guests} />
      </main>
    );
  };
  return () => {
    const { value, error } = found;
    if (value !== undefined) {
      return written(value, taken.value ?? []);
    }
    if (error === null) {
      return <main class="cabin wide" aria-busy="true" />;
    }
    return error instanceof Unreachable ? (
      <main class="none wide">
        <h1>We can't reach the lake just now</h1>
        <p>{error.message}</p>
        <button type="button" class="press" onClick={() => found.refresh()}>
          Try again
        </button>
      </main>
    ) : (
      <>{here.missing()}</>
    );
  };
});
