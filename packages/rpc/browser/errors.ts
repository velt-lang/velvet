// velvet/rpc, a page's half: what a call throws. Explained in src/errors.velt.

export interface Issue {
  field: string;
  says: string;
}

export class ServerFnError extends Error {
  constructor(
    readonly status: number,
    says: string,
    readonly code = "",
  ) {
    super(says);
  }
}

export class InputError extends ServerFnError {
  constructor(readonly issues: Issue[]) {
    super(400, "Something in it isn't right.");
  }
}

export class OutOfDate extends ServerFnError {
  constructor() {
    super(409, "This version is too old for the server.");
  }
}

export class Unreachable extends Error {}
