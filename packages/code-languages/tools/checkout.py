# code-languages, a tool's part: reads the files of a checkout, among them JSON as VS Code writes it, with comments and commas too many.
# It keeps count of what it has read, so that the tool can tell whether these are the files that it is meant for.

import hashlib
import json
import os
import plistlib


class Checkout:
    def __init__(self, root):
        self.root = root
        self._read = {}

    def text(self, path):
        with open(os.path.join(self.root, path), 'rb') as f:
            data = f.read()
        # (A checkout on Windows may have other ends of lines.)
        data = data.replace(b'\r\n', b'\n')
        self._read[path] = hashlib.sha256(data).hexdigest()
        return data.decode('utf-8-sig')

    def json(self, path):
        return lenient(self.text(path), path)

    def grammar(self, path):
        """JSON, or TextMate's own form, a property list."""
        text = self.text(path)
        return lenient(text, path) if path.endswith('.json') else plistlib.loads(text.encode())

    def exists(self, path):
        return os.path.exists(os.path.join(self.root, path))

    def folders(self, path):
        return sorted(n for n in os.listdir(os.path.join(self.root, path)) if os.path.isdir(os.path.join(self.root, path, n)))

    def digest(self):
        """Of all that was read, by name."""
        return hashlib.sha256(''.join(f'{p} {self._read[p]}\n' for p in sorted(self._read)).encode()).hexdigest()


def lenient(text, name):
    """JSON without its comments and without commas before a closing bracket."""
    out = []
    i = 0
    while i < len(text):
        c = text[i]
        if c == '"':
            end = i + 1
            while text[end] != '"':
                end += 2 if text[end] == '\\' else 1
            out.append(text[i:end + 1])
            i = end + 1
        elif text.startswith('//', i):
            end = text.find('\n', i)
            i = len(text) if end < 0 else end
        elif text.startswith('/*', i):
            i = text.index('*/', i) + 2
        else:
            if c in '}]':
                while out and out[-1].isspace():
                    out.pop()
                if out and out[-1] == ',':
                    out.pop()
            out.append(c)
            i += 1
    try:
        return json.loads(''.join(out))
    except ValueError as e:
        raise SystemExit(f'{name} is no JSON: {e}')
