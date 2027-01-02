// velvet/web: the page's half with all of it, for a writer that adds no import where `useData` is written. `velt build --js` and `velt dev --js` write the
// modules that a file imports and no more, and know nothing of the word: with lib.ts as the half a page that loads would be told to write the name out,
// which it has. So this is the `browser` file for them, until a release written so can leave out a module that nothing needs; a save that brings a page its first `useData`
// finds what loads already there. (The stand-in joiner takes lib.ts, and what loads by the word.)

import "./answer";

export * from "./lib";
