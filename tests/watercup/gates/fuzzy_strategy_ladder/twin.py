"""Twin for tools/fuzzy_match.py:fuzzy_find_and_replace (the strategy ladder).

Harness walk: branch(old == new); if identical -> valstr "identical"; else branch(0), call the ladder, branch(strategy
> 0), then valstr of the strategy NUMBER (or "0"). Fixture is "content\\x1fold\\x1fnew\\x1freplace_all".

The reference names strategies (exact, line_trimmed, ...) while the port numbers them 1..9, so the mapping below is
the PORT's ladder read off lib/libfuzzymatch/fuzzy_match.c (exact=1, line_trimmed=2, whitespace_normalized=3,
indentation_flexible=4, escape_normalized=5, trimmed_boundary=6, unicode_normalized=7, block_anchor=8,
context_aware=9). A reference strategy with NO number here means the port has no rung for it -- that is a real gap
and the twin reports -1 so the cup diverges visibly instead of hiding it.
"""
import os
import sys

from watercup_twin_runtime import TwinBase
from watercup_py import Cup

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
NUM = {
    "exact": 1,
    "line_trimmed": 2,
    "whitespace_normalized": 3,
    "indentation_flexible": 4,
    "escape_normalized": 5,
    "trimmed_boundary": 6,
    "unicode_normalized": 7,
    "block_anchor": 8,
    "context_aware": 9,
}
_NS = None


def _load():
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    from tools import fuzzy_match as m
    return m


class _Twin(TwinBase):
    PY_MODULE = "tools/fuzzy_match.py"
    PY_FN = "fuzzy_find_and_replace"
    C_FN = "fuzzy_strategy_ladder"

    def _fields(self, idx, inputs):
        parts = inputs[idx].split("\x1f")
        while len(parts) < 4:
            parts.append("")
        content, old_s, new_s, ra = parts[:4]
        return content, old_s, new_s, (ra or "0")

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        content, old_s, new_s, ra = self._fields(idx, inputs)
        if old_s == new_s and old_s:
            return "identical"
        new_content, count, strat, err = _NS.fuzzy_find_and_replace(
            content, old_s, new_s, ra.strip() not in ("", "0"))
        if not strat:
            return "0"
        return str(NUM.get(strat, -1))

    def trace(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        content, old_s, new_s, ra = self._fields(idx, inputs)
        c = Cup(getattr(self, "_cup_label", self.C_FN))
        if old_s and new_s and old_s == new_s:
            c.branch(True)
            c.valstr("identical")
            return c.finalize()
        c.branch(False)
        _, _, strat, _ = _NS.fuzzy_find_and_replace(
            content, old_s, new_s, ra.strip() not in ("", "0"))
        num = NUM.get(strat, -1) if strat else 0
        c.branch(num > 0)
        c.valstr(str(num if num > 0 else 0))
        return c.finalize()


_t = _Twin()
trace = _t.trace
run = _t.run
