"""Writes web/browser/tags/*.d.ts from web-html/src/*.velt, a file for a file, so that both checkers know the same tags. `--check`: says whether they are up to date, and writes nothing."""
import os
import sys

here = os.path.dirname(os.path.abspath(__file__))
to = here + "/../web/browser/tags"
FILES = ["aria", "element", "event", "handlers", "global", "content", "embedded", "forms", "svg-filter", "svg", "lib"]


def for_tsc(name):
    first, rest = open(f"{here}/src/{name}.velt", encoding="utf-8").read().split("\n", 1)
    assert first.startswith("//"), name
    # The core's types are the page's own there, and `Html` is nothing that a page's script has. (`TrustedHtml` is the page's own class: trusted.ts.)
    rest = rest.replace('from "velvet/core"', 'from "../index"').replace('from "./trusted"', 'from "../trusted"').replace('export { Html } from "./out";\n', "")
    return f"// Made from packages/web-html/src/{name}.velt by packages/web-html/for_tsc.py: change it there.\n{rest}"


stale = []
for name in FILES:
    out, now = f"{to}/{name}.d.ts", for_tsc(name)
    if os.path.exists(out) and open(out, encoding="utf-8").read() == now:
        continue
    stale.append(f"packages/web/browser/tags/{name}.d.ts")
    if "--check" not in sys.argv:
        os.makedirs(to, exist_ok=True)
        open(out, "w", encoding="utf-8", newline="\n").write(now)
if stale and "--check" in sys.argv:
    sys.exit(f"{', '.join(stale)}: not what packages/web-html/for_tsc.py writes")
