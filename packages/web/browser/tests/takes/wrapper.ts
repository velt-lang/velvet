// web (internal), a test's page: a package's own function around useData, under a name of its own.

import type { AsyncState, Context } from "velvet/core";

export function shelf({ useData }: Context<{}>, of: string): AsyncState<string[]> {
  return useData(["shelf", of], async () => [of]);
}
