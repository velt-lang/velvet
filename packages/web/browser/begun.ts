// `velvet/web/begun`: what a page imports where it starts, if something in it is begun before it is shown. (begins.ts is the core's half of it; a page that
// begins nothing has neither in its script.)

import { Cursor } from "./cursor";
import { target } from "velvet/core/page/part";
import "velvet/core/page/begins";

target.beside = () => new Cursor(document.createDocumentFragment(), null, false);
