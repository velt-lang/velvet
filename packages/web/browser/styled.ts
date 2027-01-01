// velvet/web: a style as an object out of a spread. A script of the page that writes the word `style` takes this in (transform.mjs), and with it style.ts; a
// page where nobody writes the word has neither, and a spread there has nothing to do a style object with.

import { more } from "./place";
import { setStyle } from "./style";

more.style = setStyle;
