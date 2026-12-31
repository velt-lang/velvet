// The program's place: it has the canvas, and hears of presses and sizes by messages.
import { start } from "./draw.mjs";

let board = null;
const clock = () => performance.timeOrigin + performance.now();
onmessage = async ({ data: { canvas, press, size, webgl } }) => {
  const heard = clock();
  try {
    if (canvas) {
      board = await start(canvas, webgl);
      return postMessage({ ready: true });
    }
    if (size) return await board?.size(...size);
    await board.turn();
    postMessage({ press, heard, drawn: clock() });
  } catch (error) {
    postMessage({ error: error.message });
  }
};
