# L12: safety and speed

**Goal.** Nobody else's text runs, nobody sees another's data, nothing is left behind, and all of it stays quick. And a second pair of eyes: this lane reads what L1 to L5 write.

**Folder:** tests alone: `common/` (`foreign`, `server/`, `bench/`, `breaks.txt`), and tests beside each package after a word with its lane. **Check:** `scripts/framework.sh --breaks --budgets`.

## What is there

`foreign` (text in every place it can stand), `server/many.velt` (200 requests at once on one worker and four, each with its own state; 30,000 that end in every way leave
nothing), 18 breaks that the common apps notice, budgets against the same pages by hand.

## What to do

1. **Attack the server's HTML:** each place times each sign that means something there; random texts through the parser of a browser and back, the tree compared.
2. **Data for the page's script:** `</script>`, `<!--`, U+2028, lone surrogates, `__proto__` as a key, very deep and very large.
3. **Takeover of a page that somebody changed:** a browser's extension, a translator, a proxy that adds a script.
4. **A reader that goes away** in the middle of a late part, one that reads a byte at a time, a load that never answers: what is open is closed, and memory stays level.
5. **Requests at once** for an hour, with stores, provided values, error scopes and late data; under the checking build of Velt too.
6. **Random apps:** a tree of components, lists and slots changed at random. The page after the changes has to be what a new one with the same state shows.
   `packages/native/tests/random.velt` does it for a window.
7. **Budgets:** the aim is to be close to the version by hand. First look where the time goes; then fill in the third column of `common/budgets.txt`, what
   0.7.0 is to reach, and tell each lane its line. Bring the ceiling down after every improvement, so that nobody loses it again.

**As reader:** run the checks yourself, break one thing the change is about and see a test fail, look for what the tests don't say. Write down what must change and what may.

**Budget:** all of `common/budgets.txt`.

## Traps

- A machine in the cloud changes its speed by a factor of two: compare in turn, in the same program or browser, or count instructions.
- valgrind counts without the processor's instructions for hashes: what hashes looks dearer than it is.
- A test of many tasks proves nothing if each ends before the next begins: give them something to wait for.
- `process.exit` in a program that counts its blocks: there is no count then. Look at its memory, before and after.
