// cabins: all cabins as cards, beside the filters.

import { router } from "velvet/router";
import type { PageProps } from "velvet/router";
import { component } from "velvet/web";
import { Link } from "velvet/web/router";
import { daysOf, saidSpan } from "../days";
import { cabins } from "../lines";
import { narrowed } from "../narrowed";
import { all } from "../routes";
import { CabinCard } from "./card";
import { Filters } from "./filters";

export const All = component<PageProps<typeof all>>(({ props, useData, computed }) => {
  const days = () => daysOf(props.query.from, props.query.to);
  const free = useData(
    () => ["free", ...days()],
    () => {
      const [from, to] = days();
      return cabins.free({ from, to });
    },
    // (Other days are another question: what was found stays until its answer is there.)
    { keepPrevious: true },
  );
  const found = computed(() => narrowed(free.value ?? [], props.query));
  const count = (): string => {
    const [from, to] = days();
    const many = found.value.length;
    if (from !== "" && to !== "") {
      return `${many} free from ${saidSpan(from, to)}`;
    }
    return many === (free.value ?? []).length
      ? `All ${many}`
      : `${many} of ${(free.value ?? []).length}`;
  };
  return () => (
    <main class="list wide">
      <header>
        <h1>Cabins</h1>
        <p role="status">{count()}</p>
      </header>
      <div class="beside">
        <Filters query={props.query} />
        {found.value.length === 0 && free.state === "ready" ? (
          <div class="none">
            <h2>No cabin has all of that</h2>
            <p>Other words or other days help most. After that, the sauna.</p>
            <Link class="more" to={all.to()}>
              Begin again with all 24
            </Link>
          </div>
        ) : (
          <div class="cards">
            {found.value.map((card, i) => (
              <CabinCard
                key={card.slug}
                of={card}
                from={props.query.from}
                to={props.query.to}
                guests={props.query.guests}
                first={i < 3}
                sizes="(max-width: 40rem) 100vw, (max-width: 60rem) 50vw, 30vw"
              />
            ))}
          </div>
        )}
      </div>
    </main>
  );
});
