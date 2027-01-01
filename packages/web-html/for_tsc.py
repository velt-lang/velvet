"""Writes web/browser/jsx-runtime.d.ts from web-html/src/lib.velt, so that both checkers know the same tags."""
import os
here = os.path.dirname(os.path.abspath(__file__))
s = open(here + "/src/lib.velt").read()
types = s[s.index("/**\n * One of these stands"):]
out = here + "/../web/browser/jsx-runtime.d.ts"
d = open(out).read()
a, b = d.index("// from web-html/src/lib.velt\n"), d.index("export namespace JSX")
open(out, "w").write(d[:a] + "// from web-html/src/lib.velt\n" + types + "\n" + d[b:])
