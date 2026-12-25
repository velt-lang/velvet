# code-languages, a tool's part: whose each grammar and theme is, and under which licence, as VS Code records it: in the file itself, the
# cgmanifest.json of its extension, and ThirdPartyNotices.txt. Whatever has no licence that we know ends the tool with an error, and so
# does a text with somebody's mail address.

import os
import re

from source import kebab

VSCODE = 'microsoft/vscode'
VELT = 'velt-lang/velt'
VELVET = 'velt-lang/velvet'

MIT = 'Permission is hereby granted, free of charge'

# A licence by the name that a cgmanifest.json gives it: what we call it, and words that its text must have.
KNOWN = {
    'MIT': ('MIT', MIT),
    'MIT License': ('MIT', MIT),
    'BSD': ('BSD, 3 clauses', 'Redistribution and use in source and binary forms'),
    'Apache-2.0': ('Apache 2.0', 'TERMS AND CONDITIONS FOR USE, REPRODUCTION, AND DISTRIBUTION'),
    'TextMate Bundle License': ('TextMate bundle', 'Permission to copy, use, modify, sell and distribute this software is granted'),
}

# Files that don't say where they are from. Those of VS Code itself have its licence.
FROM = {
    'extensions/git-base/syntaxes/ignore.tmLanguage.json': [VSCODE],
    'extensions/javascript/syntaxes/Regular Expressions (JavaScript).tmLanguage': ['textmate/javascript.tmbundle'],
    'extensions/markdown-math/syntaxes/md-math-block.tmLanguage.json': [VSCODE],
    'extensions/markdown-math/syntaxes/md-math-fence.tmLanguage.json': [VSCODE],
    'extensions/markdown-math/syntaxes/md-math-inline.tmLanguage.json': [VSCODE],
    'extensions/markdown-math/syntaxes/md-math.tmLanguage.json': [VSCODE, 'James-Yu/LaTeX-Workshop'],
    'extensions/prompt-basics/syntaxes/prompt.tmLanguage.json': [VSCODE],
    'extensions/search-result/syntaxes/searchResult.tmLanguage.json': [VSCODE],
    'extensions/typescript-basics/syntaxes/jsdoc.js.injection.tmLanguage.json': [VSCODE],
    'extensions/typescript-basics/syntaxes/jsdoc.ts.injection.tmLanguage.json': [VSCODE],
}

# What the files of one repository are derived from, and whose manifest says so, where its own licence doesn't say it.
C_BUNDLE = ('cpp', 'textmate/c.tmbundle')
ALSO = {
    'jeff-hykin/better-c-syntax': C_BUNDLE,
    'jeff-hykin/better-cpp-syntax': C_BUNDLE,
    'jeff-hykin/better-objc-syntax': C_BUNDLE,
    'jeff-hykin/better-objcpp-syntax': C_BUNDLE,
    'NVIDIA/cuda-cpp-grammar': C_BUNDLE,
    'microsoft/vscode-markdown-tm-grammar': ('markdown-basics', 'textmate/markdown.tmbundle'),
}

# A licence that VS Code's manifests don't name, as KNOWN has it. It was read there.
UNRECORDED = {'Colorsublime/Colorsublime-Themes': 'MIT'}

# Where the commit that VS Code names has no clear licence, a later one that has: the grammar and the eight themes are the same at both.
READ_AT = {
    'textmate/groovy.tmbundle': '6f903cacfb2d5397a350eeb73bc36b2c40f3da70',
    'Colorsublime/Colorsublime-Themes': '35bb2455a2167d5c55afdd537caf71f39ae15723',
}

ADDRESS = re.compile(r'[\w.+-]+@[\w-]+(?:\.[\w-]+)*\.[a-z]{2,}', re.I)


class Licences:
    def __init__(self, vscode, own, version, extra):
        """`own`: what isn't in VS Code's records: name, text and commit or version by repository. `version`: VS Code's. `extra`: texts
        by the names of the files here that belong to a licence and that VS Code doesn't have, or has otherwise."""
        self._vscode = vscode
        self._extra = extra
        self._notices = notices(vscode.text('ThirdPartyNotices.txt'))
        self._own = {VSCODE: ('MIT', vscode.text('LICENSE.txt'), version)} | own
        self._texts = {}
        self._lines = []

    def add(self, module, path, version=None):
        """Records whose `module` is, made of the grammar or theme `path`, which calls `version` what it was made from itself."""
        extension = path.split('/')[1]
        if path in FROM:
            named = [(extension, r, '') for r in FROM[path]]
        elif found := re.fullmatch(r'https://github\.com/([^/]+/[^/]+)/commit/([0-9a-f]{40})', version or ''):
            named = [(extension, *found.groups())]
            if also := ALSO.get(found.group(1)):
                named.append((*also, ''))
        elif extension == 'theme-defaults':
            named = [(extension, VSCODE, '')]
        elif extension.startswith('theme-'):
            named = [(extension, 'Colorsublime/Colorsublime-Themes', '')]
        else:
            raise SystemExit(f'{path} does not say where it is from')
        for of, repository, commit in named:
            self._line(module, path, of, repository, commit)

    def add_own(self, module, path, named):
        """The same for one that isn't in this VS Code: `named` has its repositories, each with a commit or "" for the one we know."""
        for repository, commit in named:
            self._line(module, path, '', repository, commit)

    def _line(self, module, path, extension, repository, commit):
        if repository in self._own:
            name, text, known = self._own[repository]
            commit = commit or known
        else:
            record = self._record(extension, repository)
            commit = READ_AT.get(repository) or commit or record['component']['git']['commitHash']
            name, text = self._read(repository, record)
        place = f'licences/{kebab(repository)}.txt'
        self._texts[place] = '\n'.join(line.rstrip() for line in text.strip().split('\n')) + '\n'
        self._lines.append(' | '.join((module, path, f'https://github.com/{repository}', commit, name, place)))

    def _record(self, extension, repository):
        for r in self._vscode.json(f'extensions/{extension}/cgmanifest.json')['registrations']:
            url = r['component'].get('git', {}).get('repositoryUrl', '')
            if url.lower() == f'https://github.com/{repository}'.lower():
                return r
        raise SystemExit(f'extensions/{extension}/cgmanifest.json has nothing of {repository}')

    def _read(self, repository, record):
        """The licence of `repository`: its name, and its text."""
        text = '\n'.join(lines(record.get('licenseDetail') or [])) or self._notices.get(repository.lower(), '')
        name = record.get('license') or UNRECORDED.get(repository, '')
        if name not in KNOWN:
            raise SystemExit(f'{repository} has a licence that is not known: "{name}"')
        for other in self._extra.get(f'{kebab(repository)}.txt', []):
            text += '\n\n' + '-' * 60 + '\n\n' + other
        ours, words = KNOWN[name]
        if words not in ' '.join(text.split()):
            raise SystemExit(f'the licence of {repository} is said to be {name}, and its text is another')
        # (Many are MIT for what was made of a TextMate bundle, whose licence is in their text too.)
        both = all(KNOWN[n][1] in ' '.join(text.split()) for n in ('MIT', 'TextMate Bundle License'))
        return ('MIT, TextMate bundle' if both else ours), text

    def written(self, head):
        """The files to write: SOURCES.txt, which begins with `head`, and the text of each licence."""
        return self._texts | {'SOURCES.txt': head + ''.join(f'{line}\n' for line in sorted(self._lines))}


def without_addresses(files):
    for path, text in files.items():
        if found := ADDRESS.search(text):
            raise SystemExit(f'{path} has a mail address: {found.group()}')


def texts_in(folder):
    out = {}
    for name in sorted(os.listdir(folder)):
        with open(os.path.join(folder, name), encoding='utf-8') as f:
            out[name] = [f.read()]
    return out


def lines(detail):
    """A text's lines; one manifest has them in a list of their own."""
    for d in detail:
        if isinstance(d, list):
            yield from lines(d)
        else:
            yield d


def notices(text):
    """The licences in ThirdPartyNotices.txt, by repository: each stands between two lines of dashes, behind its name and address."""
    found = {}
    for part in re.split(r'^-{57}$', text, flags=re.M):
        head = re.match(r'\s*(?:\S.*\n)+?https://github\.com/(\S+?)/?\n', part)
        if head:
            found.setdefault(head.group(1).lower(), part[head.end():].strip())
    return found
