// The common apps' own: what an app says while it runs, so that a test sees the order of things and how often they ran.

let lines: string[] = [];

export function say(line: string): void {
  lines.push(line);
}

/** What was said since the last call. */
export function taken(): string[] {
  const all = lines;
  lines = [];
  return all;
}
