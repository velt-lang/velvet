// castle-fall: what its first worker gives the program: the way to the page (fall.mjs).

import fall from "./fall.mjs";

export default ({ port }) => ({ "castle:fall": fall({ port }) });
