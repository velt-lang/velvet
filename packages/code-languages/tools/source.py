# code-languages, a tool's part: writes values as Velt, laid out as `velt fmt` does it, so that what is generated passes its check.

import json
import re

WIDTH = 100


class Name(str):
    """Something that is written as it is: a constant's name, `darkPlus.text`."""


def kebab(name):
    """As files are named: `cpp_embedded_latex` is `cpp-embedded-latex`."""
    return re.sub(r'[^a-z0-9]+', '-', name.lower().replace('+', '-plus')).strip('-')


def camel(name):
    first, *others = kebab(name).split('-')
    return first + ''.join(o.capitalize() for o in others)


def shouted(name):
    return kebab(name).replace('-', '_').upper()


def minified(value):
    """`value` as JSON in one line. What can't be seen is escaped: some of it would be lost in an editor."""
    text = json.dumps(value, ensure_ascii=False, separators=(',', ':'))
    return ''.join(c if c.isprintable() else json.dumps(c)[1:-1] for c in text)


def literal(text):
    return json.dumps(text, ensure_ascii=False)


def flat(value):
    if isinstance(value, Name):
        return str(value)
    if isinstance(value, str):
        return literal(value)
    if isinstance(value, bool):
        return 'true' if value else 'false'
    if isinstance(value, int):
        return str(value)
    if isinstance(value, list):
        return '[' + ', '.join(flat(v) for v in value) + ']'
    if not value:
        return '{}'
    return '{ ' + ', '.join(f'{k}: {flat(v)}' for k, v in value.items()) + ' }'


def is_broken(value):
    """Lists of several objects, and objects that have such a list, have a line for each part, however short they are."""
    if isinstance(value, dict):
        return any(is_broken(v) for v in value.values())
    if not isinstance(value, list):
        return False
    return any(is_broken(v) for v in value) or len(value) > 1 and all(isinstance(v, dict) and len(v) > 1 for v in value)


def written(value, indent=0, used=0):
    """`value` where `used` letters stand before it in its line and one more behind it."""
    one = flat(value)
    if isinstance(value, (str, int)) or not value or used + len(one) + 1 <= WIDTH and not is_broken(value):
        return one
    inner = ' ' * (indent + 2)
    lines = []
    if isinstance(value, list):
        for v in value:
            lines.append(f'{inner}{written(v, indent + 2, indent + 2)},\n')
        return '[\n' + ''.join(lines) + ' ' * indent + ']'
    for k, v in value.items():
        text = written(v, indent + 2, indent + 4 + len(k))
        # A text that is too long for the line of its name has one of its own.
        if isinstance(v, str) and indent + 4 + len(k) + len(text) + 1 > WIDTH:
            lines.append(f'{inner}{k}:\n{inner}  {text},\n')
        else:
            lines.append(f'{inner}{k}: {text},\n')
    return '{\n' + ''.join(lines) + ' ' * indent + '}'


def constant(name, kind, value, of_class=False):
    head = f'export const {name}: {kind} = '
    if isinstance(value, dict):
        # All fields below each other, whether or not they would fit into one line.
        fields = []
        for k, v in value.items():
            text = written(v, 2, 4 + len(k))
            if isinstance(v, str) and 4 + len(k) + len(text) + 1 > WIDTH:
                fields.append(f'  {k}:\n    {text},\n')
            else:
                fields.append(f'  {k}: {text},\n')
        before, after = (f'new {kind}(', ')') if of_class else ('', '')
        return head + before + '{\n' + ''.join(fields) + '}' + after + ';\n'
    return head + written(value, 0, len(head)) + ';\n'


def imports(names):
    """`names`: from which module which names. The modules by name, those of other packages first."""
    order = sorted(names, key=lambda m: (m.startswith('.'), m))
    lines = []
    for module in order:
        inside = ', '.join(names[module])
        line = f'import {{ {inside} }} from "{module}";\n'
        if len(line) - 1 > WIDTH:
            line = 'import {\n' + ''.join(f'  {n},\n' for n in names[module]) + f'}} from "{module}";\n'
        lines.append(line)
    return ''.join(lines)
