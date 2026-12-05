"""Twin for tools/fuzzy_match.py:_detect_escape_drift.

Harness cup = three WCUP_VALSTR (old, new, content), then a branch/loop ladder, then one more branch and the
ERR/NONE token. The ladder is a pure function of the three fields, so it is reproduced here exactly as the
harness writes it; the VALUE comes from the reference (None -> NONE, message -> ERR). Keeping the two
separate is deliberate: a trace mismatch then means the walk disagrees, and a value mismatch means the
classification disagrees, instead of one masking the other.

Fixture format: "old|new|content" -- the same split the harness does.
"""
import os
import sys

from watercup_twin_runtime import TwinBase
from watercup_py import Cup

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
SUSPECTS = ("\\'", '\\"')
_NS = None


def _load():
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    from tools import fuzzy_match as m
    return m


def _split(raw):
    p1 = raw.find("|")
    if p1 < 0:
        return "", "", ""
    p2 = raw.find("|", p1 + 1)
    if p2 < 0:
        return raw[:p1], raw[p1 + 1:], ""
    return raw[:p1], raw[p1 + 1:p2], raw[p2 + 1:]


class _Twin(TwinBase):
    PY_MODULE = "tools/fuzzy_match.py"
    PY_FN = "_detect_escape_drift"
    C_FN = "fuzzy_match_detect_escape_drift"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        old_s, new_s, content = _split(inputs[idx])
        got = _NS._detect_escape_drift(content, [(0, len(content))], old_s, new_s)
        return "NONE" if got is None else "ERR"

    def trace(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        old_s, new_s, content = _split(inputs[idx])
        c = Cup(getattr(self, "_cup_label", self.C_FN))
        c.valstr(old_s)
        c.valstr(new_s)
        c.valstr(content)
        has_suspects = any(s in new_s for s in SUSPECTS)
        c.branch(has_suspects)
        err = False
        if has_suspects:
            c.loop()
            for s in SUSPECTS:
                if err:
                    break
                hit = (s in new_s) and (s in old_s) and (s not in content)
                c.branch(hit)
                if hit:
                    err = True
        got = _NS._detect_escape_drift(content, [(0, len(content))], old_s, new_s)
        # The harness's FINAL branch is branch(err) where err is the port's answer -- i.e. the last stage of the
        # reference chain (newline-literal drift, backslash doubling), not the quote-suspect formula above.
        c.branch(got is not None)
        c.valstr("NONE" if got is None else "ERR")
        return c.finalize()


_t = _Twin()
trace = _t.trace
run = _t.run
