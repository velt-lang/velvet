// What code on the server carried for the page's script (`Last.carry` of velvet/core): read by its key. In a script only when a file of the page imports it.

import { page } from "velvet/core/page/sent";

/**
 * The text that was carried under `key`; null: none. It is what was true when the page was written, so it is read where a page starts; what has to be fresh
 * is `useData`'s. A read is a read: who asks again gets the same.
 */
export const carried = (key: string): string | null => page.carried?.[key] ?? null;
