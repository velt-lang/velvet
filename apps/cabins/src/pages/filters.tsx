// cabins: the filters beside the list. What is typed, dragged or ticked follows at once and stands in the address; without a script they are a form.

import { router } from "velvet/router";
import type { PageProps } from "velvet/router";
import { component } from "velvet/web";
import { daysOf } from "../days";
import { PLACES } from "../narrowed";
import { all } from "../routes";
import { When } from "./when";

/** Above the dearest night: any price. */
const MOST = 200;

export const Filters = component<{ query: PageProps<typeof all>["query"] }>((
  { props, signal, watch, inject },
) => {
  const here = inject(router);
  const wanted = signal({
    ...props.query,
    from: daysOf(props.query.from, props.query.to)[0],
    to: daysOf(props.query.from, props.query.to)[1],
    most: props.query.most > 0 ? props.query.most : MOST,
  });
  const place = () => all.to({ ...wanted, most: wanted.most >= MOST ? 0 : wanted.most });
  watch(
    () => place().href,
    () => {
      // (In the place of the one before: back leads to the page one came from, and not through each step of a slider.)
      here.replace(place());
    },
  );
  const tick = (name: "lake" | "sauna" | "dogs", says: string) => (
    <label class="tick">
      <input type="checkbox" name={name} value="1" model={() => wanted[name]} />
      <span>{says}</span>
    </label>
  );
  return () => (
    <form
      class="filters"
      action="/cabins"
      method="get"
      aria-label="Narrow the list"
      onSubmit={(e) => e.preventDefault()}
    >
      <label class="named words">
        Look for
        <input
          type="search"
          name="q"
          autocomplete="off"
          placeholder="heron, ferns, Mossfall"
          model={() => wanted.q}
        />
      </label>
      <When
        from={wanted.from}
        to={wanted.to}
        choose={(from, to) => {
          wanted.from = from;
          wanted.to = to;
        }}
      />
      <label class="named where">
        Where
        <select name="place" model={() => wanted.place}>
          <option value="">Anywhere</option>
          {PLACES.map((one) => (
            <option key={one} value={one}>
              {one}
            </option>
          ))}
        </select>
      </label>
      <label class="named slide">
        <span>
          A night up to <output>{wanted.most >= MOST ? "any price" : `€${wanted.most}`}</output>
        </span>
        <input type="range" name="most" min={70} max={MOST} step={5} model={() => wanted.most} />
      </label>
      <fieldset>
        <legend>Room for</legend>
        <label class="named">
          Guests
          <select
            name="guests"
            onChange={(e) => {
              wanted.guests = Number(e.currentTarget.value);
            }}
          >
            {[...Array(9).keys()].map((n) => (
              <option key={`${n}`} value={`${n}`} selected={n === wanted.guests}>
                {n === 0 ? "Any" : `${n} or more`}
              </option>
            ))}
          </select>
        </label>
        <label class="named">
          Beds
          <select
            name="beds"
            onChange={(e) => {
              wanted.beds = Number(e.currentTarget.value);
            }}
          >
            {[...Array(6).keys()].map((n) => (
              <option key={`${n}`} value={`${n}`} selected={n === wanted.beds}>
                {n === 0 ? "Any" : `${n} or more`}
              </option>
            ))}
          </select>
        </label>
      </fieldset>
      <div class="ticks">
        {tick("lake", "By a lake")}
        {tick("sauna", "Sauna")}
        {tick("dogs", "Dogs welcome")}
      </div>
      <label class="named sorts">
        Sort by
        <select name="sort" model={() => wanted.sort}>
          <option value="ours">In our order</option>
          <option value="price">The cheapest</option>
          <option value="stars">The best liked</option>
          <option value="guests">The largest</option>
        </select>
      </label>
      <button class="press plain">Show them</button>
    </form>
  );
});
