// web (internal), a test's page: where such a page says what became of its load, for run.mjs to read.

export const say = (what: string): void => void Object.assign(globalThis, { said: what });
