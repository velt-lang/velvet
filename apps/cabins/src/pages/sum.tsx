// cabins: what a stay costs, line by line.

import { component } from "velvet/web";
import type { Cabin, Day } from "../lines";
import { priceOf } from "../price";

export const Sum = component<{ of: Cabin; from: Day; to: Day }>(
  ({ props }) => () => {
    const { of, from, to } = props;
    const price = priceOf(of, from, to);
    return (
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
    );
  },
);
