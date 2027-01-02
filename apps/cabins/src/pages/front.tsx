// cabins: the front page.

import { router } from "velvet/router";
import { component } from "velvet/web";
import { Link } from "velvet/web/router";
import { cabins } from "../lines";
import { PLACES } from "../narrowed";
import { all } from "../routes";
import { CabinCard } from "./card";
import { Shown } from "./picture";
import { When } from "./when";

const SEASONS: readonly [string, string][] = [
  [
    "Spring",
    "The ice goes in a single night, with a noise like furniture. Then birch leaves, and prices before the summer.",
  ],
  [
    "Summer",
    "Light until eleven. The lakes are warm enough from the end of June, and warm from the middle of July.",
  ],
  [
    "Autumn",
    "Mushrooms, mist, and the stove for a reason. Our quietest weeks, and the ones we take ourselves.",
  ],
  [
    "Winter",
    "Skates, stars, and a sauna with a hole in the ice beside it. Roads are cleared by eight.",
  ],
];

const Find = component<{}>(({ signal, inject }) => {
  const here = inject(router);
  const wanted = signal({ place: "", from: "", to: "", guests: 2 });
  return () => (
    <form
      class="find"
      action="/cabins"
      method="get"
      onSubmit={(e) => {
        e.preventDefault();
        here.push(all.to({ ...wanted }));
      }}
    >
      <label>
        Where
        <select name="place" model={() => wanted.place}>
          <option value="">Anywhere</option>
          {PLACES.map((place) => (
            <option key={place} value={place}>
              {place}
            </option>
          ))}
        </select>
      </label>
      <When
        from={wanted.from}
        to={wanted.to}
        choose={(from, to) => {
          wanted.from = from;
          wanted.to = to;
        }}
      />
      <label>
        Guests
        <input type="number" name="guests" min={1} max={8} model={() => wanted.guests} />
      </label>
      <button class="press">Find a cabin</button>
    </form>
  );
});

export const Front = component<{}>(({ useData }) => {
  const chosen = useData("chosen", () => cabins.chosen());
  return () => (
    <main>
      <header class="first">
        <div class="far-off">
          <Shown
            of={{
              file: "stillwater",
              seen: "Low sun filters through the trees above a lakeside cabin and its reflection",
            }}
            sizes="max(100vw, 165svh)"
            first
          />
        </div>
        <div class="words wide">
          <h1>Where the water holds still</h1>
          <p>
            Twenty-four log cabins by two lakes and in one long valley. No reception desk, no
            neighbours to speak of, and firewood enough.
          </p>
        </div>
        <div class="wide">
          <Find />
        </div>
      </header>
      <section class="part wide">
        <div class="top">
          <h2>Three to begin with</h2>
          <Link class="more" to={all.to()}>
            See all 24 cabins
          </Link>
        </div>
        <div class="chosen">
          {(chosen.value ?? []).map((card, i) => (
            <CabinCard
              key={card.slug}
              of={card}
              from=""
              to=""
              guests={2}
              sizes={i === 0 ? "(max-width: 40rem) 100vw, 60vw" : "(max-width: 40rem) 100vw, 40vw"}
            />
          ))}
        </div>
      </section>
      <section class="year">
        <div class="part wide two">
          <figure>
            <Shown
              of={{
                file: "terrace-autumn",
                seen: "The walkway up to the lodge passes a white birch with copper leaves",
              }}
              sizes="(max-width: 60rem) 100vw, 45vw"
            />
          </figure>
          <div>
            <h2>Four good reasons, one for each season</h2>
            <ul>
              {SEASONS.map(([name, says]) => (
                <li key={name}>
                  <h3>{name}</h3>
                  <p>{says}</p>
                </li>
              ))}
            </ul>
          </div>
        </div>
      </section>
    </main>
  );
});
