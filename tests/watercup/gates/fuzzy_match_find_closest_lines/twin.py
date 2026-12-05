"""Twin for tools/fuzzy_match.py:find_closest_lines.

Fixture is a JSON array [old_string, content, context_lines, max_results]; the answer is the reference's formatted
hint block, emitted verbatim. The harness emits the PORT's fuzzy_match_find_closest_lines(...) for the same fields and
no trace, so this cup compares the two strings and nothing else -- the previous cup compared a private line-number
list against a formatted block, which could never match.
"""
import json
import os
import sys

from watercup_twin_runtime import TwinBase

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
_NS = None


def _load():
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    from tools import fuzzy_match as m
    return m


class _Twin(TwinBase):
    PY_MODULE = "tools/fuzzy_match.py"
    PY_FN = "find_closest_lines"
    C_FN = "wc_find_closest"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        spec = json.loads(inputs[idx])
        old_s, content = spec[0], spec[1]
        ctx = int(spec[2]) if len(spec) > 2 else 2
        mx = int(spec[3]) if len(spec) > 3 else 3
        return _NS.find_closest_lines(old_s, content, ctx, mx)


_t = _Twin()
trace = _t.trace
run = _t.run
