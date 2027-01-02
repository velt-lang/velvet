// cabins: what stands around every page and stays when another one comes.

import { router } from "velvet/router";
import type { LayoutProps } from "velvet/router";
import { component } from "velvet/web";
import { Link } from "velvet/web/router";
import { acts } from "../acts";
import { people } from "../lines";
import { all, home, signIn, trips } from "../routes";

export const Frame = component<LayoutProps>(({ slots, inject, useData }) => {
  const here = inject(router);
  const { turnLook } = inject(acts);
  const me = useData("me", () => people.me());
  return () => (
    <>
      <nav class={here.isAt(home.to()) ? "bar over wide" : "bar wide"} aria-label="The site">
        <Link class="name" to={home.to()}>
          Stillwater
        </Link>
        <Link to={all.to()} within>
          Cabins
        </Link>
        <Link to={trips.to()} within>
          My trips
        </Link>
        {(me.value ?? "") === "" && (
          <Link class="far" to={signIn.to()}>
            Sign in
          </Link>
        )}
        <button class="look" type="button" aria-label="Light or dark" onClick={() => turnLook()}>
          <svg width="20" height="20" viewBox="0 0 24 24" aria-hidden="true">
            <path d="M20 14.2A8.3 8.3 0 1 1 9.8 4a6.6 6.6 0 0 0 10.2 10.2z" />
          </svg>
        </button>
      </nav>
      {slots.default?.()}
      <footer class="foot">
        <div class="wide">
          <span class="name">Stillwater</span>
          <span>24 cabins, two lakes, one valley</span>
          <span>A made-up place: nothing here can be paid for.</span>
        </div>
      </footer>
    </>
  );
});
