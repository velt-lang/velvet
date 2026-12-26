"""Writes tests/data/suite.json: the JSON Schema Test Suite, for the drafts that this package knows, without its comments.

    git clone https://github.com/json-schema-org/JSON-Schema-Test-Suite <suite>
    git -C <suite> checkout 5010d028b8ad1ae1cce4ee85e495730cd38f374a
    python3 packages/code-json/tools/suite.py <suite> packages/code-json/tests/data/suite.json
"""

import json
import os
import sys

COMMIT = "5010d028b8ad1ae1cce4ee85e495730cd38f374a"
LICENCE = (
    f"The JSON Schema Test Suite, https://github.com/json-schema-org/JSON-Schema-Test-Suite at {COMMIT}, without its comments. "
    "Copyright (c) 2012 Julian Berman. MIT: licences/json-schema-test-suite.txt"
)
DRAFTS = [4, 6, 7, 2019, 2020]
KNOWN = {"description", "data", "valid", "comment"}


class Number(str):
    """A number as the suite spells it: 1.0 and 1e400 are to stay what they are."""


def written(value):
    if isinstance(value, Number):
        return str(value)
    if isinstance(value, dict):
        return "{" + ",".join(json.dumps(k) + ":" + written(v) for k, v in value.items()) + "}"
    if isinstance(value, list):
        return "[" + ",".join(map(written, value)) + "]"
    return json.dumps(value)


def fits(compatibility, draft):
    """Whether tests with this "compatibility" ("6", "<=2019", "=7", several with commas; none: all) are for `draft`."""
    fitting = True
    for part in filter(None, (p.strip() for p in (compatibility or "").split(","))):
        number = int(part.lstrip("<="))
        if part.startswith("<="):
            fitting = draft <= number
        elif part.startswith("="):
            fitting = draft == number
        else:
            fitting = draft >= number
        if draft <= number:
            break
    return fitting


def files(tests):
    """Those of the suite itself, then the optional ones with their folders: each one's name there, and its path."""
    yield from ((name[:-5], os.path.join(tests, name)) for name in sorted(os.listdir(tests)) if name.endswith(".json"))
    for folder, _, names in sorted(os.walk(os.path.join(tests, "optional"))):
        for name in sorted(names):
            if name.endswith(".json"):
                yield os.path.relpath(folder, tests) + "/" + name[:-5], os.path.join(folder, name)


def case(name, group, compatibility):
    drafts = [d for d in DRAFTS if fits(group.get("compatibility") or compatibility, d)]
    if not drafts:
        return None
    made = {"in": name, "about": group["description"], "drafts": [Number(d) for d in drafts]}
    if group.get("tags"):
        made["tags"] = group["tags"]
    made["schema"] = group["schema"]
    if group.get("externalSchemas"):
        made["others"] = group["externalSchemas"]
    made["tests"] = [[t["description"], t["data"], t["valid"]] for t in group["tests"]]
    for unknown in {k for t in group["tests"] for k in t} - KNOWN:
        sys.exit(f"{name}: a test has {unknown}, which this program doesn't know")
    return made


def main(suite, out):
    cases = []
    for name, path in files(os.path.join(suite, "validation", "tests")):
        with open(path, encoding="utf-8") as f:
            text = json.load(f, parse_float=Number, parse_int=Number)
        whole = isinstance(text, dict)
        for group in text["tests"] if whole else text:
            made = case(name, group, text.get("compatibility") if whole else None)
            if made is not None:
                cases.append(made)
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write('{"licence":' + json.dumps(LICENCE) + ',\n"cases":[\n' + ",\n".join(map(written, cases)) + "\n]}\n")
    print(f"{len(cases)} groups, {sum(len(c['tests']) for c in cases)} tests")


main(*sys.argv[1:])
