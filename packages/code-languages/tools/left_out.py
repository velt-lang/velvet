# code-languages, a tool's part: what of VS Code's isn't in this package, and why. To have one of them take it off the list and run
# generate.py and samples.py: the tests then name what they still expect without it. (The themes' licence goes into `UNRECORDED` in
# licences.py too.)

THEMES = ('abyss', 'kimbie-dark', 'monokai', 'monokai-dimmed', 'quietlight', 'red', 'solarized-dark', 'solarized-light',
          'tomorrow-night-blue')

# For each the line of SOURCES.txt, the scopes of its grammars or the folders of its themes, and its samples.
LEFT_OUT = [
    ("VS Code's nine themes from Colorsublime, as it isn't clear which licence they have at the commit that they were taken from.",
     [f'extensions/theme-{name}' for name in THEMES], []),
    ("Java, whose grammar says that it is MIT, but was changed in a repository under the EPL 2.0: its licence is still to be read there.",
     ['source.java'], ['basic.java']),
    ("Groovy, whose repository has no licence at the commit that its grammar was taken from: it is still to be read there.",
     ['source.groovy'], ['test.groovy']),
    ("The grammar for messages of Git's commits, whose licence text has a mail address, and with it that language.",
     ['text.git-commit'], ['COMMIT_EDITMSG']),
]

# Of the extensions: what isn't read.
PARTS = {part for _, parts, _ in LEFT_OUT for part in parts}
SAMPLES = {sample for _, _, samples in LEFT_OUT for sample in samples}
LINES = ''.join(f'Left out: {why}\n' for why, _, _ in LEFT_OUT)
