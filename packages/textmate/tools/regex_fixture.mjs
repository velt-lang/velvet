// textmate, a tool: writes tests/fixtures/regex.json, what vscode-oniguruma finds for the patterns below. From the root:
//   node packages/textmate/tools/regex_fixture.mjs <folder with node_modules/vscode-oniguruma>
import fs from "node:fs";
import path from "node:path";
import { createRequire } from "node:module";

const home = path.resolve(process.argv[2]);
const require = createRequire(path.join(home, "package.json"));
const oniguruma = require("vscode-oniguruma");
await oniguruma.loadWASM({ data: fs.readFileSync(path.join(home, "node_modules/vscode-oniguruma/release/onig.wasm")) });

/** What a group of cases is about, and for each case a pattern, a text and where the search begins. */
const CASES = {
  "text, sets and alternatives": [
    ["b+c", "aabbc"], ["foo|bar|for", "a for"], ["(a)|(b)", "b"], ["(?:foo|fo|f)(o?)", "foo"], ["(?:f|fo|foo)$", "foo"],
    ["é|日本", "x日本"], ["[é-ü]+", "aéöü"], ["[^a]", "日"], ["", "abc", 2], ["(?:|a)b", "ab"], ["a.c", "a\nc a😀c"],
  ],
  "classes": [
    ["[]a]+", "b]a]"], ["[^]a]+", "]ab]"], ["[a-c-z]+", "yb-z"], ["[-a]+", "b-a"], ["[a-]+", "b-a"], ["[\\w&&[^a-c]]+", "abcxyz"],
    ["[^\\w&&[^a]]+", "b!a"], ["[a[bc]d]+", "xabcde"], ["[[:alpha:]_]+", "1é_1"], ["[[:^digit:]]+", "12ab"], ["[[:punct:]]+", "a+(."],
    ["[\\]\\[]+", "a[]"], ["[\\x41-\\x43]+", "xABCD"], ["[\\x{85 41}]", "bA"], ["[a-[b]]+", "a-b"], ["[[:alpha]x]+", "ax:"],
    ["[\\d.]+", "v1.25"], ["[\\b]", "a\bb"], ["[&&a]|b", "ab"], ["[a&&b]|c", "abc"],
  ],
  "words, digits and properties past ASCII": [
    ["\\w+", "«größe»"], ["\\W+", "a «»b"], ["\\d+", "a٣1"], ["\\s+", "a\u00a0\u2003b"], ["\\h+", "xfFg"], ["\\H", "a!"],
    ["\\p{Lu}\\p{Ll}+", "éÉté"], ["\\P{L}+", "ab12c"], ["\\p{^L}+", "ab12c"], ["\\p{Han}+", "ab日本c"], ["\\p{sm}", "a+"],
    ["\\p{Alphabetic}+", "1ab"], ["\\bé\\b", "aé é"], ["\\B.", "ab"],
  ],
  "repeats": [
    ["a*?b", "aab"], ["a+?", "aa"], ["a??b", "ab"], ["a{1,2}?b", "aaab"], ["(?:a*)??b", "aab"], ["(?:a+)*?b", "aab"], ["(?:a*)*?", "aab"], ["a{2}", "aaa"], ["a{2,}", "aaaa"], ["a{,2}", "aaaa"], ["a{1,2}?", "aa"], ["a{2}?", "aaa"],
    ["a{x", "a{x"], ["(?:ab){2,3}", "abababab"], ["(?:ab){2,3}c", "ababababc"], ["(?:a|b){3,}?c", "ababc"], ["a++a", "aaa"], ["a*+b", "aab"],
    ["(?:ab?)++b", "abab"], ["a{1,2}+a", "aaa"], ["a{3,1}a", "aaaa"], ["(?:a*)*b", "aac"], ["(?:a*)+", "aab"], ["(a|b)*", "abb"],
    ["(?:(a)|b)*", "ab"], ["(?:\\w{3,8}\\s){2,9}x", "abc defg hij x"], ["(?:[ab]{2}c?){12,20}", "ababcababababababcabababababababab"],
    ["(?:x??)*y", "xxy"], ["(?:a?){3,}b", "aab"], ["\".*?\"", "a \"b\" \"c\""], ["[^\"]*\"", "日本\""], [".*\\.", "a.日.b"],
  ],
  "groups that are taken as they are, and names": [
    ["(?>a|ab)c", "abc ac"], ["(?>a*)b", "aab"], ["(?<n>a)\\k<n>", "abaa"], ["(?'n'a)\\k'n'", "abaa"], ["(a)(b)\\k<-1>", "abb"],
    ["(?<n>a)|(?<n>b)\\k<n>", "bb"], ["(['\"]).*?\\1", "a 'b\"' c"], ["(?i)(a)\\1", "aA"], ["(a)?\\1b", "b aab"], ["(?:(a)|b)\\1", "baa"],
  ],
  "looks": [
    ["a(?=b)", "aab"], ["a(?!b)", "aba"], ["(?<=b)a", "aba"], ["(?<!b)a", "baa"], ["(?<=ab|c)d", "bdcd"], ["(?<!ab|c)d", "abdcdd"],
    ["(?<=a.*)c", "bcabc"], ["(?<!a.*)c", "abc"], ["(?<=^|,)\\w", "1,2", 1], ["(?<=日)本", "日本"], ["(?=(a))\\1", "ba"], ["(?!(a)b)a", "abac"],
    ["(?<=\\bfoo\\s{1,3})bar", "foobar foo  bar"], ["(?<![\\w$])if(?![\\w$])", "$if ifs if"], ["(?<=(a|bc))x", "bcx"], ["(?=[;}]|$)", "ab"],
    ["(?<!^)a", "aa"], ["(?<=ab?+)b", "ab"], ["(?<=[ab]*+)b", "abb"], ["(?<=\\n)a", "a\na"],
  ],
  "places": [
    ["^b", "a\nb"], ["a$", "a\nb"], ["\\Aa", "ba"], ["a\\z", "a\n"], ["a\\Z", "a\n"], ["\\Ga", "ba"], ["\\Ga", "ba", 1], ["$", "a\n"], ["^", "a\n", 1],
    ["\\b", " ab"], ["(?=a).*", "ba"], ["(?=a).*", "ba", 1], ["\\b(?:.*)x", " ax"], ["(?=b).*", "a\nb"], ["\\b[^\\n]*", " ab"],
    ["(?=[bc]).*", "ab"], ["(?=[bc]).*", "a".repeat(1000) + "b"],
  ],
  "options": [
    ["(?i)aé", "AÉ"], ["(?i:a)b", "Ab"], ["(?i:a)b", "AB"], ["a(?i)b|c", "aC"], ["(?-i:a)", "A a"], ["(?x) a  b # c\n c", "abc"], ["(?x)a\\ b[ ]", "a b "],
    ["(?m).", "\n"], ["(?mi:A.)b", "a\nb"], ["(?i)[^a-c]", "ABd"], ["(?i)[a-c&&[^b]]+", "bBAC"], ["(?i)k", "\u212a"], ["a(?#b)c", "ac"],
  ],
  "calls and conditions": [
    ["(?<b>\\((?:[^()]|\\g<b>)*\\))", "a(b(c)d)e"], ["(a|b\\g<1>c)", "bbacc"], ["\\g<n>(?<n>\\d)", "a12"], ["(a)\\g<-1>", "aa"], ["(?:a|\\(\\g<0>\\))", "((a))"],
    ["(a)?(?(1)b|c)", "ab"], ["(a)?(?(1)b|c)", "ac"], ["(?<n>a)?(?(<n>)b|c)", "xc"], ["(?(a)b|c)", "ac ab"], ["(a)?(?(1)b)", "c"],
    ["((a)\\g<2>?b)+", "aabab"],
  ],
  "characters": [
    ["\\t\\x41\\x{1F600}", "\tA😀"], ["\\xE6\\x97\\xA5", "日"], ["\\u65e5", "日"], ["\\101\\060", "A0"], ["\\cA|\\C-b", "\u0002"], ["\\e", "\u001b"], ["\\R", "a\r\n"],
    ["\\Rb", "\n\nb"], ["\\N\\O", "\n\na\n"], ["a\\Kb", "ab"], ["\\/\\-\\@", "/-@"], ["(?~ab)c", "xabxc"], ["\\X", "e\u0301a"],
  ],
};

const lines = [];
for (const [about, cases] of Object.entries(CASES)) {
  for (const [pattern, text, from = 0] of cases) {
    // With another one beside it, as in a grammar: alone a pattern may be searched for in another way.
    let m = null;
    try {
      m = new oniguruma.OnigScanner([pattern, "(?!)"]).findNextMatchSync(text, from);
    } catch (e) {
      console.log(`left out, since it is no pattern: ${pattern}: ${e.message}`);
      continue;
    }
    const found = m ? m.captureIndices.flatMap((c) => [c.start | 0, c.end | 0]) : [];
    lines.push("  " + JSON.stringify({ about, pattern, text, from, found }));
  }
}
fs.writeFileSync("packages/textmate/tests/fixtures/regex.json", `[\n${lines.join(",\n")}\n]\n`);
console.log(`${lines.length} cases`);
