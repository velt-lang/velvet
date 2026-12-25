"""Writes src/schema/standard.velt and standard-new.velt: JSON Schema's own schemas, as texts in the program.

    python3 packages/code-json/tools/standards.py <folder of the schemas>
    velt fmt packages/code-json

A schema that isn't in the folder yet is fetched from json-schema.org. Its addresses have no version: what is here was fetched on
2026-12-25.
"""

import json
import os
import sys
import urllib.request

SITE = "https://json-schema.org/"
OLD = [("DRAFT_4", "draft-04/schema"), ("DRAFT_6", "draft-06/schema"), ("DRAFT_7", "draft-07/schema")]
PARTS = {
    "2019-09": ["applicator", "content", "core", "format", "meta-data", "validation"],
    "2020-12": ["applicator", "content", "core", "format-annotation", "format-assertion", "meta-data", "unevaluated", "validation"],
}
WIDTH = 112
NOTE = """// They are the texts of json-schema.org, only with fewer spaces (licences/json-schema.txt), written by tools/standards.py: do not
// edit.
"""
OLD_HEAD = """// code-json (internal): JSON Schema's own schemas, drafts 4 to 7; standard-new.velt has the later ones. So a schema that is
// edited is checked and helped with like any other document, and a `$ref` to them works.
"""
NEW_HEAD = "// code-json (internal): JSON Schema's own schemas, 2019-09 and 2020-12, each in several documents.\n"


def lines(value):
    """`value` as JSON, in lines of at most WIDTH letters where that can be."""
    whole = json.dumps(value, separators=(",", ":"), ensure_ascii=False)
    if len(whole) <= WIDTH or not isinstance(value, (dict, list)) or not value:
        return [whole]
    named = isinstance(value, dict)
    items = [(json.dumps(k) + ":", v) for k, v in value.items()] if named else [("", v) for v in value]
    row, end = ("{", "}") if named else ("[", "]")
    rows = []
    for i, (name, item) in enumerate(items):
        inner = lines(item)
        inner[0] = name + inner[0]
        if i < len(items) - 1:
            inner[-1] += ","
        if len(inner) == 1 and len(row) + len(inner[0]) <= WIDTH:
            row += inner[0]
        else:
            rows += [row, *inner[:-1]]
            row = inner[-1]
    rows += [row + end] if len(row) + 1 <= WIDTH else [row, end]
    return [r for r in rows if r]


def schema(folder, address):
    path = os.path.join(folder, address.replace("/", "_") + ".json")
    if not os.path.exists(path):
        urllib.request.urlretrieve(SITE + address, path)
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def constant(name, value):
    text = "\n".join(lines(value))
    assert json.loads(text) == value and "`" not in text and "${" not in text
    return f"const {name} = `" + text.replace("\\", "\\\\") + "`;\n"


def write(out, head, folder, schemas, exported, first=""):
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(head + "\n")
        for name, address in schemas:
            f.write(constant(name, schema(folder, address)) + "\n")
        f.write(f"/** Address and text of each. */\nexport const {exported}: readonly [string, string][] = [\n{first}")
        for name, address in schemas:
            f.write(f'  ["{SITE}{address}", {name}],\n')
        f.write("];\n")


def main(folder):
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "schema")
    head = OLD_HEAD + NOTE + '\nimport { NEW_STANDARD } from "./standard-new";\n'
    write(os.path.join(out, "standard.velt"), head, folder, OLD, "STANDARD", "  ...NEW_STANDARD,\n")
    new = []
    for draft, parts in PARTS.items():
        year = draft[:4]
        for part in sorted([f"meta/{p}" for p in parts] + ["schema"]):
            new.append((f"{part.removeprefix('meta/').replace('-', '_').upper()}_{year}", f"draft/{draft}/{part}"))
    write(os.path.join(out, "standard-new.velt"), NEW_HEAD + NOTE, folder, new, "NEW_STANDARD")


main(*sys.argv[1:])
