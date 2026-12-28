# code-languages, a tool's part: what the extensions of a VS Code checkout, and Velt's own, say of their languages, grammars and themes.

import re

# `autoCloseBefore` of a language that says none.
CLOSE_BEFORE = ';:.,=}])> \n\t'

# What `config_of` and `kinds_of` find and velvet-code has no field for yet. To have one in the packs take its name out of here.
NOT_YET = {'indentation', 'enter', 'folding', 'word', 'coloured', 'kinds'}

MARKDOWN = 'text.html.markdown'
# The blocks of code that the light Markdown has colours for; the first is for HTML between its lines. Velt's are ours.
COMMON = {
    'text.html.derivative', 'text.html.basic', 'source.css', 'source.js', 'source.ts', 'source.tsx', 'source.json', 'source.yaml',
    'source.shell', 'source.python', 'source.rust', 'source.c', 'source.sql', 'source.diff',
}


class Language:
    def __init__(self, id):
        self.id = id
        self.name = ''
        self.endings = []
        self.names = []
        self.patterns = []
        self.first_line = ''
        self.config = None
        # Its own grammar, as an extension says it, and which extension that is.
        self.grammar = None
        self.extension = ''


class Grammar:
    def __init__(self, scope, path, raw):
        self.scope = scope
        self.path = path
        self.raw = raw
        # The scopes of others that it includes, in their order in the file.
        self.included = [i.split('#')[0] for i in includes(raw) if i[0] not in '#$']


class Extensions:
    def __init__(self, left_out):
        """`left_out`: scopes of grammars, and folders with themes, that are not for us."""
        self._left_out = left_out
        self.languages = {}
        self.grammars = {}
        # By scope: the grammars that go into it wherever they say.
        self.injected = {}
        self.themes = []

    def read(self, checkout, folder):
        """Adds what the extension in `folder` contributes, if it is one."""
        if not checkout.exists(f'{folder}/package.json'):
            return
        contributes = checkout.json(f'{folder}/package.json').get('contributes', {})
        if checkout.exists(f'{folder}/cgmanifest.json'):
            checkout.text(f'{folder}/cgmanifest.json')
        for said in contributes.get('languages', []):
            self._language(checkout, folder, said)
        for said in contributes.get('grammars', []):
            path = joined(folder, said['path'])
            scope = said['scopeName']
            # (Read even so: the checkout's digest is the same whatever is left out.)
            raw = checkout.grammar(path)
            if scope in self._left_out:
                continue
            if scope not in self.grammars:
                self.grammars[scope] = Grammar(scope, path, raw)
            elif self.grammars[scope].path != path:
                raise SystemExit(f'two files are for the scope {scope}')
            self._inject(scope, said.get('injectTo', []))
            # VS Code takes the last where a language has several.
            if 'language' in said:
                language = self.languages[said['language']]
                language.grammar = said
                language.extension = folder
        if contributes.get('themes'):
            texts = checkout.json(f'{folder}/package.nls.json')
            for said in contributes['themes']:
                checkout.text(joined(folder, said['path']))
                if folder in self._left_out:
                    continue
                self.themes.append((texts[said['label'].strip('%')], said['uiTheme'], joined(folder, said['path'])))

    def add(self, path, raw, targets):
        """A grammar that no extension has, or instead of the one that it has; it goes into those of `targets`."""
        self.grammars[raw['scopeName']] = Grammar(raw['scopeName'], path, raw)
        self._inject(raw['scopeName'], targets)

    def _inject(self, scope, targets):
        for target in targets:
            self.injected.setdefault(target, []).append(scope)

    def _language(self, checkout, folder, said):
        language = self.languages.setdefault(said['id'], Language(said['id']))
        language.name = language.name or (said.get('aliases') or [''])[0]
        # (One extension of VS Code's says `*.log.?`, which no name can end with.)
        endings = [e for e in said.get('extensions', []) if '*' not in e]
        patterns = said.get('filenamePatterns', [])
        whole = [p for p in patterns if not re.search(r'[*?/]', p)]
        language.endings += [e for e in endings if e not in language.endings]
        language.names += [n for n in said.get('filenames', []) + whole if n not in language.names]
        language.patterns += [p for p in patterns if p not in whole]
        language.first_line = said.get('firstLine') or language.first_line
        if 'configuration' in said:
            language.config = checkout.json(joined(folder, said['configuration']))

    def scopes_injected(self, scope):
        """Those that go into the grammar of `scope`, each once: an injection into `text.html` is one into `text.html.markdown` too."""
        parts = scope.split('.')
        return list(dict.fromkeys(s for i in range(len(parts)) for s in self.injected.get('.'.join(parts[:i + 1]), [])))

    def scopes_needed(self, language, full=False):
        """The scope of the language's own grammar, those that go into it, and all that they include, but of what Markdown does only
        the COMMON ones unless `full`. VS Code has no grammar for some; `absent` names them."""
        own = language.grammar['scopeName']
        needed = [own, *self.scopes_injected(own)]
        for scope in needed:
            included = dict.fromkeys(self.grammars[scope].included)
            if scope == MARKDOWN and not full:
                included = [s for s in included if s in COMMON]
            needed += [s for s in included if s in self.grammars and s not in needed]
        return needed

    def absent(self):
        return sorted({s for g in self.grammars.values() for s in g.included if s not in self.grammars})


def joined(folder, path):
    return f'{folder}/{path.removeprefix("./")}'


def includes(value):
    if isinstance(value, dict):
        for k, v in value.items():
            if k == 'include' and isinstance(v, str):
                yield v
            else:
                yield from includes(v)
    elif isinstance(value, list):
        for v in value:
            yield from includes(v)


def pair(value):
    open, close = (value['open'], value['close']) if isinstance(value, dict) else value
    return {'open': open, 'close': close}


def closing(value):
    out = pair(value)
    if isinstance(value, dict) and value.get('notIn'):
        out['notIn'] = value['notIn']
    return out


def pattern(value):
    """A regular expression of JavaScript's, which some write with flags."""
    if isinstance(value, str):
        return {'source': value}
    out = {'source': value['pattern']}
    if value.get('flags'):
        out['flags'] = value['flags']
    return out


def named(said, names):
    """The patterns of `said` under our names for them."""
    return {ours: pattern(said[theirs]) for theirs, ours in names.items() if said.get(theirs)}


def on_enter(rule):
    out = named(rule, {'beforeText': 'before', 'afterText': 'after', 'previousLineText': 'previous'})
    action = rule['action']
    out['indent'] = action['indent']
    if 'appendText' in action:
        out['append'] = action['appendText']
    if 'removeText' in action:
        out['remove'] = action['removeText']
    return out


def config_of(said):
    """What a language-configuration.json says, as our `LanguageConfig` has it."""
    out = {}
    comments = {}
    line = said.get('comments', {}).get('lineComment')
    # (`{ comment, noIndent }` in one of them.)
    line = line['comment'] if isinstance(line, dict) else line
    if line:
        comments['line'] = line
    if block := said.get('comments', {}).get('blockComment'):
        comments['block'] = pair(block)
    if comments:
        out['comments'] = comments
    brackets = [pair(p) for p in said.get('brackets', [])]
    if brackets:
        out['brackets'] = brackets
    # Without pairs of its own a language's brackets close by themselves, as in VS Code.
    if pairs := [closing(p) for p in said['autoClosingPairs']] if 'autoClosingPairs' in said else brackets:
        out['closing'] = pairs
    if 'surroundingPairs' in said:
        out['surrounding'] = [pair(p) for p in said['surroundingPairs']]
    out['closeBefore'] = said.get('autoCloseBefore', CLOSE_BEFORE)
    if 'colorizedBracketPairs' in said:
        out['coloured'] = [pair(p) for p in said['colorizedBracketPairs']]
    if 'wordPattern' in said:
        out['word'] = pattern(said['wordPattern'])
    if rules := said.get('indentationRules'):
        out['indentation'] = named(rules, {
            'increaseIndentPattern': 'increase', 'decreaseIndentPattern': 'decrease',
            'indentNextLinePattern': 'nextLine', 'unIndentedLinePattern': 'ignore'})
    if rules := said.get('onEnterRules'):
        out['enter'] = [on_enter(r) for r in rules]
    folding = named(said.get('folding', {}).get('markers', {}), {'start': 'start', 'end': 'end'})
    if said.get('folding', {}).get('offSide'):
        folding['offSide'] = True
    if folding:
        out['folding'] = folding
    return {k: v for k, v in out.items() if k not in NOT_YET}


def kinds_of(grammar):
    """What the tokens of some scopes count as, whatever their names say: "other", "comment", "string" or "regex"."""
    said = {} if 'kinds' in NOT_YET else grammar.get('tokenTypes', {})
    return [{'scope': scope, 'kind': kind} for scope, kind in said.items()]
