# code-languages, a tool's part: what of VS Code's isn't in this package, and why. To have one of them take it off the list and run
# generate.py and samples.py: the tests then name what they still expect without it.

# For each the line of SOURCES.txt, the scopes of its grammars or the folders of its themes, and its samples.
LEFT_OUT = [
    ("The theme Kimbie Dark, which was made of a file that says of itself that it is under CC BY-SA 3.0.",
     ['extensions/theme-kimbie-dark'], []),
    ("The grammar for messages of Git's commits, whose licence text has a mail address, and with it that language.",
     ['text.git-commit'], ['COMMIT_EDITMSG']),
]

# Of the extensions: what isn't read.
PARTS = {part for _, parts, _ in LEFT_OUT for part in parts}
SAMPLES = {sample for _, _, samples in LEFT_OUT for sample in samples}
LINES = ''.join(f'Left out: {why}\n' for why, _, _ in LEFT_OUT)
