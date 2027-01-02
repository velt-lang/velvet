// cabins: a cabin as a card. All of it leads to the cabin; the heart on it is a button of its own.

import { router } from "velvet/router";
import { component } from "velvet/web";
import { Link } from "velvet/web/router";
import { ahead } from "../ahead";
import type { Card, Day } from "../lines";
import { cabin } from "../routes";
import { Heart } from "./heart";
import { Shown } from "./picture";

/** `from`, `to`, `guests`: what somebody is looking for, which the cabin's page then knows. */
export const CabinCard = component<{
  of: Card;
  sizes: string;
  from: Day;
  to: Day;
  guests: number;
  first?: boolean;
}>(({ props, inject }) => {
  const soon = inject(ahead);
  const near = (): void => soon.near(props.of.slug);
  return () => {
    const { of, from, to, guests } = props;
    return (
      <article
        class="card"
        data-cabin={of.slug}
        onPointerEnter={near}
        onTouchStart={near}
        onFocusIn={near}
      >
        <figure>
          <Shown of={of.picture} sizes={props.sizes} first={props.first} named={false} />
        </figure>
        <Heart cabin={of.slug} name={of.name} />
        <div>
          <div class="row">
            <h3>
              <Link to={cabin.to({ slug: of.slug }, { from, to, guests: guests > 0 ? guests : 2 })}>
                {of.name}
              </Link>
            </h3>
            <span class="price">
              <b>€{of.night}</b> a night
            </span>
          </div>
          <p class="place">{of.place}</p>
        </div>
        <p class="line">{of.line}</p>
      </article>
    );
  };
});
