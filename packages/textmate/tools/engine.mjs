// textmate, a tool's part: vscode-textmate with the grammars of a `languages.json` and a theme, set up as VS Code does it.

import { readFileSync } from "node:fs";
import { createRequire } from "node:module";
import { dirname, join, resolve } from "node:path";

/** Reads JSON with comments and commas too many. */
export function readLenient(file) {
  const text = readFileSync(file, "utf8");
  const plain = text.replace(/("(?:[^"\\]|\\.)*")|\/\/[^\n]*|\/\*[^]*?\*\//g, (_, s) => s ?? "");
  return JSON.parse(plain.replace(/("(?:[^"\\]|\\.)*")|,(?=\s*[\]}])/g, (_, s) => s ?? ""));
}

function themeFile(file) {
  const theme = readLenient(file);
  const under = theme.include === undefined ? { colors: {}, rules: [] } : themeFile(join(dirname(file), theme.include));
  return {
    type: theme.type ?? under.type,
    colors: { ...under.colors, ...theme.colors },
    rules: [...under.rules, ...(theme.tokenColors ?? theme.settings ?? [])],
  };
}

const LEVELS = ["info", "warn", "error", "debug"];
const LEVEL_COLOURS = {
  dark: ["#6796e6", "#cd9731", "#f44747", "#b267e6"],
  light: ["#316bcd", "#cd9731", "#cd3131", "#800080"],
};

/** `#rgb` as `#RRGGBB`, without an alpha that says nothing, as VS Code writes colours before vscode-textmate sees them. */
function normalised(colour) {
  if (typeof colour !== "string" || !/^#([0-9a-f]{3,4}|[0-9a-f]{6}|[0-9a-f]{8})$/i.test(colour)) {
    return undefined;
  }
  const long = colour.length < 6 ? "#" + [...colour.slice(1)].map((c) => c + c).join("") : colour;
  return long.toUpperCase().replace(/^(#.{6})FF$/, "$1");
}

/** Dark or light: what the file says, else how bright its background is. */
function isLightTheme(type, background) {
  if (type !== undefined) {
    return type === "light";
  }
  const [r, g, b] = [1, 3, 5].map((i) => parseInt((normalised(background) ?? "#000000").slice(i, i + 2), 16));
  return r * 0.299 + g * 0.587 + b * 0.114 > 127;
}

/** A theme as VS Code gives it to vscode-textmate: rules without a scope are left out for the editor's own colours. */
export function readTheme(file) {
  const { type, colors, rules } = themeFile(file);
  const isLight = isLightTheme(type, colors["editor.background"]);
  const settings = [{
    settings: {
      foreground: colors["editor.foreground"] ?? (isLight ? "#333333" : "#BBBBBB"),
      background: colors["editor.background"] ?? (isLight ? "#FFFFFF" : "#1E1E1E"),
    },
  }, ...rules.filter((r) => r.scope !== undefined && r.scope.length > 0)];
  if (!rules.some((r) => String(r.scope) === "token.info-token")) {
    LEVELS.forEach((l, i) => {
      const foreground = LEVEL_COLOURS[isLight ? "light" : "dark"][i];
      settings.push({ scope: `token.${l}-token`, settings: { foreground } });
    });
  }
  const plain = settings.map((r) => {
    const { fontStyle, foreground, background } = r.settings;
    return { ...r, settings: { fontStyle, foreground: normalised(foreground), background: normalised(background) } };
  });
  return { name: "theme", settings: plain };
}

/**
 * `modules` is a folder in which `vscode-textmate` and `vscode-oniguruma` are installed. `kind` can be `vscode-textmate/wasm`,
 * which has all of it in WebAssembly.
 */
export async function engine(modules, languagesFile, themePath, kind = "vscode-textmate") {
  const require = createRequire(resolve(modules, "x.js"));
  const languages = JSON.parse(readFileSync(languagesFile, "utf8"));
  const byScope = new Map(languages.map((l) => [l.scope, l]));
  const { INITIAL, Registry, parseRawGrammar } = kind.endsWith("/wasm")
    ? await require(kind).loadWASM(readFileSync(require.resolve(kind).replace("main.js", "vscode-textmate.wasm")))
    : require(kind);
  const oniguruma = require("vscode-oniguruma");
  await oniguruma.loadWASM(readFileSync(require.resolve("vscode-oniguruma/release/onig.wasm")).buffer);
  const registry = new Registry({
    onigLib: Promise.resolve({
      createOnigScanner: (patterns) => new oniguruma.OnigScanner(patterns),
      createOnigString: (s) => new oniguruma.OnigString(s),
    }),
    loadGrammar: async (scope) => {
      const l = byScope.get(scope);
      if (l === undefined) {
        return null;
      }
      const file = join(dirname(languagesFile), l.path);
      return parseRawGrammar(readFileSync(file, "utf8"), file);
    },
    getInjections: (scope) => byScope.get(scope)?.injected,
  });
  registry.setTheme(readTheme(themePath));
  const grammar = (scope) => {
    const l = byScope.get(scope);
    const pairs = (keys, values) => Object.fromEntries(keys.map((k, i) => [k, values[i]]));
    return registry.loadGrammarWithConfiguration(scope, l.language, {
      embeddedLanguages: pairs(l.embeddedScopes, l.embeddedLanguages),
      tokenTypes: pairs(l.kindSelectors, l.kinds),
      balancedBracketSelectors: l.balanced,
      unbalancedBracketSelectors: l.unbalanced,
    });
  };
  return { INITIAL, languages, registry, grammar };
}

/** The scope for a file: that of the language with the longest fitting ending, the last of them, as VS Code has it. */
export function scopeFor(languages, file) {
  let best = null;
  let longest = 0;
  for (const l of languages) {
    for (const ending of l.endings) {
      if (file.toLowerCase().endsWith(ending.toLowerCase()) && ending.length >= longest) {
        best = l.scope;
        longest = ending.length;
      }
    }
  }
  return best;
}

export function linesOf(file) {
  return readFileSync(file, "utf8").split(/\r\n|\r|\n/);
}
