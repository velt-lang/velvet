// common/rps: the shop's products as `shared`, in the folder that is given: several threads read them, and nobody copies or counts them.
import { readFileSync, rmSync, writeFileSync } from "node:fs";

const at = process.argv[2], text = readFileSync(`${at}/shop-data.ts`, "utf8");
const was = "export const PRODUCTS: readonly Product[] = Array.from({ length: 30 }, (_, i) => ({";
if (!text.includes(was)) throw new Error("shop-data.ts is another one");
writeFileSync(`${at}/shop-data.velt`, `${text.replace(was, "const make = (): Product[] => Array.from({ length: 30 }, (_, i): Product => ({")}\nexport const PRODUCTS: shared<readonly Product[]> = shared(make() as readonly Product[]);\n`);
rmSync(`${at}/shop-data.ts`);
