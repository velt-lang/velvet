// common: an app with a spread on a tag, for the size of its script (page.mjs): what it weighs more than unspread.tsx is what a spread costs a page, its
// attributes, handlers and a model; no file of it writes what a look of several properties is given by, so nothing of that is in it.

import { component } from "velvet";

const more = { title: "a title", lang: "en" };

export const App = component(() => () => <p {...more}>x</p>);
