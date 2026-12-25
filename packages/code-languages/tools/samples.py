# code-languages, a tool: writes tests/samples.json, the first lines of VS Code's own samples and the tokens that it says they have.
#   python3 -I packages/code-languages/tools/samples.py <a checkout of VS Code>
# All of them, whole, are compared by tools/compare.velt.

import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True

from left_out import SAMPLES  # noqa: E402

FOLDER = 'extensions/vscode-colorize-tests/test'
# Of each sample so many letters, to the end of a line.
LETTERS = 140
# Those for one mistake that was once made; the others show a whole language.
FOR_ONE_MISTAKE = re.compile(r'issue|freeze|^\d|^test\d|^test-(?!brackets|jsdoc)|_off|\.mm$|regexp')


def read(root, *path):
    with open(os.path.join(root, FOLDER, *path), encoding='utf-8', newline='') as f:
        return f.read()


def tokens_of(lines, result, names):
    """For each line where its tokens begin and which of `names` their scopes are, by twos."""
    all = []
    at = 0
    for line in lines:
        tokens = []
        start = 0
        while start < len(line):
            scopes = result[at]['t']
            tokens += [len(line[:start].encode('utf-16-le')) // 2, names.setdefault(scopes, len(names))]
            start += len(result[at]['c'])
            at += 1
        all.append(tokens)
    return all


def main(root):
    samples = []
    for file in sorted(os.listdir(os.path.join(root, FOLDER, 'colorize-fixtures'))):
        if file in SAMPLES or FOR_ONE_MISTAKE.search(file):
            continue
        lines = re.split(r'\r\n|\r|\n', read(root, 'colorize-fixtures', file))
        count = 1
        while count < len(lines) and sum(len(x) for x in lines[:count]) < LETTERS:
            count += 1
        lines = lines[:count]
        names = {}
        tokens = tokens_of(lines, json.loads(read(root, 'colorize-results', file.replace('.', '_', 1) + '.json')), names)
        samples.append({'file': file, 'lines': lines, 'scopes': list(names), 'tokens': tokens})
    text = ',\n'.join(json.dumps(s, ensure_ascii=False, separators=(',', ':')) for s in samples)
    with open(os.path.join(os.path.dirname(HERE), 'tests', 'samples.json'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(f'[\n{text}\n]\n')
    print(f'{len(samples)} samples')


if len(sys.argv) != 2:
    raise SystemExit('samples.py <a checkout of VS Code>')
main(sys.argv[1])
