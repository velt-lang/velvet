// web: cabins-booked.mjs: the second half of both walks through apps/cabins (cabins-walk.mjs): booking in two steps, trips, joining, signing out and in. Without a
// script each step is a form that the browser sends; with it no document comes but for who signs in or out. Somebody else, who is faster, is a fetch beside it.

const day = (ahead) => new Date(Date.now() + ahead * 86400000).toISOString().slice(0, 10);
const text = (value) => JSON.stringify(value);
/** (Further ahead than the stays that the site begins with.) */
export const stay = (ahead, guests = 2) => `from=${day(ahead)}&to=${day(ahead + 4)}&guests=${guests}`;
/** Whether the server has answered so many calls of this name since the page came. (What a button shows is there before that.) */
export const answered = (name, many = 1) => `performance.getEntriesByType("resource").filter((one) => one.name.endsWith(${text(name)}) && one.responseEnd > 0).length >= ${many}`;

/** Somebody else books by the server's function, from no page of ours. */
async function another(at, cabin, ahead) {
  const booking = { cabin, from: day(ahead), to: day(ahead + 4), guests: 2, dog: false, name: "Ben", email: "ben@x.example", note: "" };
  const headers = { "content-type": "application/json", origin: at, "sec-fetch-site": "same-origin" };
  return (await fetch(`${at}/rpc/trips/book`, { method: "POST", headers, body: JSON.stringify({ v: booking }) })).status;
}

/** Types into a field as the page's script hears it. */
const typed = (tab, name, value) => tab.evaluate(`(() => { const field = document.querySelector(${text(`.steps [name=${name}]`)}); field.focus(); field.value = ${text(value)}; for (const type of ["input", "change"]) field.dispatchEvent(new Event(type, { bubbles: true })); })()`);

/** Two writes that a browser sends at once after its first page, before either is answered: both are there on the next page. */
export async function atOnce(tab, { go, count, is }, check) {
  await tab.send("Network.clearBrowserCookies");
  await go("/cabins");
  await tab.evaluate("for (const heart of [...document.querySelectorAll('.card .heart')].slice(0, 2)) heart.click()");
  check("two hearts at the same moment are both answered", await is("both answers", answered("/hearts/set", 2)));
  await go("/trips");
  check("  and both are kept, though they are the first that a browser gives", (await count(".cards .card")) === 2, `${await count(".cards .card")}`);
}

export async function bookedPlain(tab, at, { documents, next, go, shown, count, path, click }, check) {
  await go(`/book/heron-point?who=1&guests=9`);
  check("booking without days or with too many guests: the first step, with what is wrong beside it", (await shown("h1")) === "Your stay" && (await shown("#days-wrong")).startsWith("Choose the day") && (await shown("#guests-wrong")).includes("sleeps"));
  check("  and the browser's own fields for the days", await tab.evaluate("document.querySelector('.steps input[name=from]').offsetWidth > 50 && document.querySelector('.steps .ours').offsetWidth === 0"));
  await typed(tab, "from", day(200));
  await typed(tab, "to", day(204));
  await typed(tab, "guests", "2");
  await next(() => click(".steps .press"));
  check("a stay that suits leads to the second step", (await shown("h1")) === "Who is coming?" && (await path()).includes("who=1"), await path());
  await typed(tab, "name", "Ann Lind");
  await next(() => click(".steps .press"));
  check("no address: the page again, the fault beside its field, the name still there", (await shown("#email-wrong")).startsWith("An address") && (await shown("#name-wrong")) === "" && (await tab.evaluate("document.querySelector('[name=name]').value")) === "Ann Lind");
  await typed(tab, "email", "ann@x.example");
  await next(() => click(".steps .press"));
  check("mended: booked, and thanks", (await shown("h1")) === "It is yours" && /^\/trips\/\d+\?thanks=1$/.test(await path()), await path());
  const mine = (await path()).split("?")[0];
  await go(`/book/heron-point?${stay(210)}&who=1`);
  check("somebody else books the same days meanwhile", (await another(at, "heron-point", 210)) === 200);
  await typed(tab, "name", "Ann");
  await typed(tab, "email", "ann@x.example");
  await next(() => click(".steps .press"));
  check("  and who was later hears it, at the days", (await shown("h1")) === "Your stay" && (await shown("#days-wrong")).startsWith("Somebody has one of these nights"), await shown("main"));
  await go("/join");
  for (const [name, value] of [["name", "Ann"], ["email", "plain@x.example"], ["password", "short"]]) await typed(tab, name, value);
  await next(() => click(".steps .press"));
  check("joining with a short password: said there, and the password isn't in the page", (await shown("#password-wrong")).startsWith("8 letters") && (await tab.evaluate("document.querySelector('[name=email]').value + document.querySelector('[name=password]').value")) === "plain@x.example");
  await typed(tab, "password", "a long secret");
  await next(() => click(".steps .press"));
  check("joined: the trip of before is there, and the cabin that was kept", (await path()) === "/trips" && (await shown(".known")).startsWith("You are Ann.") && (await count(".trips li")) === 1 && (await count(".cards .card")) === 1, await shown("main"));
  await next(() => click(".trips a"));
  await next(() => click(".give .press"));
  check("the trip is given back by a form", (await path()) === mine && (await shown("h1")) === "Cancelled", await path());
  await go("/trips");
  await next(() => click(".known .more"));
  await go(mine);
  check("signed out it is nobody's here: 404", documents.at(-1) === 404, `${documents.at(-1)}`);
}

export async function bookedScripted(tab, at, { documents, go, shown, count, path, click, is, must }, check) {
  await go(`/cabins/quiet-bay?${stay(200)}`);
  const pages = documents.length;
  await tab.evaluate("window.mark = 'still here'");
  await click(".ask .press");
  check("to booking, with the days that were chosen", (await is("the first step", "document.querySelector('.book h1')?.textContent === 'Your stay'")) && (await count(".day.in")) >= 1 && (await shown(".chose .all")).startsWith("Total€"), await shown(".chose"));
  const second = "document.querySelector('.book h1').textContent === 'Who is coming?'";
  await click(".steps .press");
  check("  on to the second step", await is("the second step", second));
  await click(".steps .press");
  check("  nothing typed: each fault beside its field, and no request", (await shown("#name-wrong")) !== "" && (await shown("#email-wrong")) !== "" && (await tab.evaluate("performance.getEntriesByType('resource').every((one) => !one.name.includes('trips/book'))")));
  await typed(tab, "name", "Ann Lind");
  check("  a fault goes as soon as it is mended", (await shown("#name-wrong")) === "" && (await shown("#email-wrong")) !== "");
  await tab.evaluate("history.back()");
  await must("the first step", "document.querySelector('.book h1').textContent === 'Your stay'");
  await click(".steps .press");
  await must("the second step", second);
  check("  back and on again: the name is still there", (await tab.evaluate("document.querySelector('[name=name]').value")) === "Ann Lind");
  await typed(tab, "email", "ann@x.example");
  check("somebody else books the same days meanwhile", (await another(at, "quiet-bay", 200)) === 200);
  await click(".steps .press");
  check("  who was later is at the days again, the calendar as it is now", (await is("the days", "document.querySelector('#days-wrong')?.textContent.startsWith('Somebody has one of these nights')")) && (await count(".day.from:disabled")) === 1, await shown("main"));
  await tab.evaluate("(() => { const all = [...document.querySelectorAll('.day')], at = all.findIndex((one) => one.classList.contains('to')); all[at].click(); })()");
  await must("the day one leaves asked for", "document.querySelector('.turn .quiet').textContent.startsWith('And the day')");
  await tab.evaluate("(() => { const all = [...document.querySelectorAll('.day:not(:disabled)')], at = all.findIndex((one) => one.classList.contains('from')); all[at + 3].click(); })()");
  await must("three nights", "document.querySelectorAll('.day.in').length === 2");
  await click(".steps .press");
  await must("the second step", second);
  await tab.evaluate("window.seen = []; new MutationObserver(() => { const now = document.querySelector('h1')?.textContent; if (now !== window.seen.at(-1)) window.seen.push(now); }).observe(document.body, { childList: true, subtree: true, characterData: true })");
  await click(".steps .press");
  check("other days: booked, and thanks", (await is("thanks", "document.querySelector('h1')?.textContent === 'It is yours'")) && /^\/trips\/\d+\?thanks=1$/.test(await path()), await shown("main"));
  check("  and nothing else was shown on the way", !(await tab.evaluate("window.seen")).includes("Your stay"), String(await tab.evaluate("window.seen")));
  await click(".trip > .more");
  check("it is among the trips", await is("the list", "document.querySelectorAll('.trips li').length === 1"));
  check("no document was loaded in all that either", documents.length === pages && (await tab.evaluate("window.mark")) === "still here", `${documents.length - pages}`);
  await click(".known .more:last-of-type");
  await must("the door", "document.querySelector('.door h1')?.textContent === 'Join us'");
  for (const [name, value] of [["name", "Ann"], ["email", "scripted@x.example"], ["password", "a long secret"]]) await typed(tab, name, value);
  await click(".steps .press");
  check("joined: a new document, the trip and what was kept still there", (await is("the list", "document.querySelector('.known')?.textContent.startsWith('You are Ann.')")) && (await tab.evaluate("window.mark === undefined")) && (await count(".trips li")) === 1 && (await count(".cards .card")) === 1, await shown("main"));
  await tab.evaluate("window.mark = 'still here'");
  await click(".trips a");
  await must("the trip", "document.querySelector('.give') !== null");
  await click(".give .press");
  check("given back in place", (await is("the word", "document.querySelector('.trip h1').textContent === 'Cancelled'")) && (await count(".give")) === 0 && (await tab.evaluate("window.mark")) === "still here");
  await click(".bar a[href='/trips']");
  await must("the list", "document.querySelector('.known button') !== null");
  await click(".known button");
  check("signed out: a new document, with nothing of hers", (await is("the front page", "location.pathname === '/' && document.querySelector('.first') !== null")) && (await tab.evaluate("window.mark === undefined")));
  await go("/trips");
  check("  nor among the trips", (await count(".trips li")) === 0 && (await count(".cards .card")) === 0);
  await atOnce(tab, { go, count, is }, check);
}
