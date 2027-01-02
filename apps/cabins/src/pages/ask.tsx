// cabins: what a stay costs, adding up while one chooses, and the way on to booking it. Which days and how many stand in the address.

import { router } from "velvet/router";
import { component } from "velvet/web";
import { acts } from "../acts";
import { nightsOf, said, today } from "../days";
import type { Cabin, Day } from "../lines";
import { priceOf } from "../price";
import { booking, cabin } from "../routes";
import { nightsSaid } from "./calendar";

interface Asked {
  of: Cabin;
  from: Day;
  to: Day;
  guests: number;
}

/** Why these days won't do; "": they will, or aren't chosen yet. */
function against({ of, from, to }: Asked): string {
  const nights = nightsOf(from, to);
  return nights > 0 && nights < of.fewest ? `${nightsSaid(of.fewest)} at least here.` : "";
}

export const Ask = component<Asked>(({ props, inject }) => {
  const here = inject(router);
  const { show } = inject(acts);
  const on = (): void => {
    const { of, from, to, guests } = props;
    if (nightsOf(from, to) >= of.fewest) {
      here.push(booking.to({ slug: of.slug }, { from, to, guests }));
    } else {
      show("when");
    }
  };
  return () => {
    const { of, from, to, guests } = props;
    const nights = nightsOf(from, to);
    const price = priceOf(of, from, to);
    const wrong = against(props);
    return (
      <>
        <form
          class="ask"
          action={`/book/${of.slug}`}
          method="get"
          onSubmit={(e) => {
            e.preventDefault();
            on();
          }}
        >
          <p class="night">
            €{of.night} <small>a night, €{of.weekend} at the weekend</small>
          </p>
          <div class="days">
            <label class="plain">
              <small>Arrive</small>
              <input type="date" name="from" min={today()} value={from} />
            </label>
            <label class="plain">
              <small>Leave</small>
              <input type="date" name="to" min={today()} value={to} />
            </label>
            <button type="button" class="ours" onClick={() => show("when")}>
              <small>Arrive</small>
              {from === "" ? "Choose a day" : said(from)}
            </button>
            <button type="button" class="ours" onClick={() => show("when")}>
              <small>Leave</small>
              {to === "" ? "Choose a day" : said(to)}
            </button>
            <label>
              <small>Guests, {of.guests} at most</small>
              <input
                type="number"
                name="guests"
                min={1}
                max={of.guests}
                value={Math.min(guests, of.guests)}
                onInput={(e) => {
                  const many = Number(e.currentTarget.value);
                  if (many >= 1 && many <= of.guests) {
                    here.replace(cabin.to({ slug: of.slug }, { from, to, guests: many }));
                  }
                }}
              />
            </label>
          </div>
          <button class="press">
            {nights < of.fewest ? "Choose your days" : `Book ${nightsSaid(nights).toLowerCase()}`}
          </button>
          <p class="against" role="status">
            {wrong}
          </p>
          {nights > 0 && (
            <dl class="sum">
              {price.weekend > 0 && (
                <div>
                  <dt>
                    {price.weekend} weekend {price.weekend === 1 ? "night" : "nights"}
                  </dt>
                  <dd>€{price.weekend * of.weekend}</dd>
                </div>
              )}
              {price.other > 0 && (
                <div>
                  <dt>
                    {price.other} {price.other === 1 ? "night" : "nights"}
                  </dt>
                  <dd>€{price.other * of.night}</dd>
                </div>
              )}
              <div>
                <dt>Cleaning</dt>
                <dd>€{price.cleaning}</dd>
              </div>
              <div class="all">
                <dt>Total</dt>
                <dd>€{price.euros}</dd>
              </div>
            </dl>
          )}
        </form>
      </>
    );
  };
});

/** The same under the thumb, on a phone. */
export const Stay = component<Asked>(({ props, inject }) => {
  const here = inject(router);
  const { show } = inject(acts);
  return () => {
    const { of, from, to, guests } = props;
    const ready = nightsOf(from, to) >= of.fewest;
    return (
      <div class="stay">
        <span>
          <b>€{ready ? priceOf(of, from, to).euros : of.night}</b>
          <small>{ready ? nightsSaid(nightsOf(from, to)) : "a night"}</small>
        </span>
        <button
          type="button"
          class="press"
          onClick={() => {
            if (ready) {
              here.push(booking.to({ slug: of.slug }, { from, to, guests }));
            } else {
              show("when");
            }
          }}
        >
          {ready ? "Book" : "Choose days"}
        </button>
      </div>
    );
  };
});
