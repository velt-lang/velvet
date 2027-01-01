// common/rps: what the shop sells. Made once when the program starts, typed, and in memory: no database is asked.

export type Product = { id: number; name: string; text: string; cents: number; stock: number };

const KINDS = ["Lamp", "Chair", "Kettle", "Rug", "Shelf", "Mirror"];
const WOODS = ["oak", "ash", "birch", "walnut", "pine"];

export const PRODUCTS: readonly Product[] = Array.from({ length: 30 }, (_, i) => ({
  id: i + 1,
  name: `${KINDS[i % 6]} "${WOODS[i % 5]} & co" ${i + 1}`,
  text: `Made by hand from ${WOODS[i % 5]} in a small workshop by the sea, and it lasts: we mend it for ten years, whatever you do with it.`,
  cents: 1900 + i * 735,
  stock: (i * 7) % 12,
}));

/** "19.00" */
export function price(cents: number): string {
  const rest = `${cents % 100}`;
  return `${Math.floor(cents / 100)}.${rest.length < 2 ? "0" : ""}${rest}`;
}
