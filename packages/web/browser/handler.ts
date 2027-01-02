// A handler that can change without touching the page, and whose errors go to the error scope around it.

import { owner } from "velvet/reactive/page/owner";
import { told } from "velvet/reactive/page/scopes";

export class Handler {
  private by = owner;
  constructor(public f: ((e: Event) => unknown) | null | undefined) {}
  handleEvent(e: Event): void {
    try {
      const after = this.f?.(e);
      if (after instanceof Promise) after.catch((e) => this.failed(e));
    } catch (e) {
      this.failed(e);
    }
  }
  private failed(e: unknown): void {
    if (!told(this.by, e)) reportError(e);
  }
}
