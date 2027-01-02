// cabins: what is fetched before somebody asks for it. A finger or a pointer that comes near a card says where it may go: the cabin is there when it is pressed.

import { defineInjectable } from "velvet/core";
import { cabins } from "./lines";
import type { Cabin } from "./lines";

export class Ahead {
  readonly #all: Map<string, Promise<Cabin>> = new Map<string, Promise<Cabin>>();

  near(slug: string): void {
    if (!this.#all.has(slug)) {
      const comes = cabins.one(slug);
      this.#all.set(slug, comes);
      // (Nobody has asked for it yet, so nobody hears that it failed: whoever goes there asks again.)
      comes.catch((_) => {
        this.#all.delete(slug);
      });
    }
  }
  /** What is on its way or there, else it is asked for now. Words and prices of a cabin stay for as long as the page does. */
  one(slug: string): Promise<Cabin> {
    this.near(slug);
    return this.#all.get(slug) ?? cabins.one(slug);
  }
}

export const ahead = defineInjectable<Ahead>("ahead", () => new Ahead());
