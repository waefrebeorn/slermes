"""Twin for tools/fuzzy_match.py:_map_normalized_positions.

IMPORTANT: this harness emits NO VALUE -- after the walk it goes straight to WCUP_FINALIZE. The cup is the
WALK ALONE, so the twin reproduces the walk (branches B1..B8, every loop tick, including the whitespace-skip
inner loop) and folds no value at all. Folding a value here would guarantee a mismatch no matter how right the
port is.

Fixture format: "<original>|<normalized>|<s:e,s:e>" with an empty third field meaning zero matches.
"""
import os

from watercup_twin_runtime import TwinBase
from watercup_py import Cup

WS = " \t"


def _parse_spans(spec):
    out = []
    for part in [x for x in spec.split(",") if x]:
        s, _, e = part.partition(":")
        out.append((int(s or 0), int(e or 0)))
    return out


def _walk(c, original, normalized, matches):
    olen, nlen = len(original), len(normalized)
    if not matches:
        c.branch(True)                      # B1
        return
    c.branch(False)

    orig_to_norm = [0] * (olen + 1)
    oi = ni = 0
    while oi < olen and ni < nlen:
        c.loop()
        if original[oi] == normalized[ni]:
            c.branch(True)                  # B2
            orig_to_norm[oi] = ni
            oi += 1
            ni += 1
        elif original[oi] in WS and normalized[ni] == " ":
            c.branch(False)
            c.branch(True)                  # B3
            orig_to_norm[oi] = ni
            oi += 1
            if oi < olen and original[oi] not in WS:
                ni += 1
        elif original[oi] in WS:
            c.branch(False)
            c.branch(False)
            c.branch(True)                  # B4
            orig_to_norm[oi] = ni
            oi += 1
        else:
            c.branch(False)
            c.branch(False)
            c.branch(False)                 # B5
            orig_to_norm[oi] = ni
            oi += 1
    while oi < olen:
        c.loop()
        orig_to_norm[oi] = nlen
        oi += 1

    starts = [-1] * (nlen + 1)
    ends = [-1] * (nlen + 1)
    for i in range(olen):
        c.loop()
        np = orig_to_norm[i]
        if starts[np] == -1:
            starts[np] = i
        ends[np] = i

    for ns, ne in matches:
        c.loop()
        if ns <= nlen and starts[ns] != -1:
            c.branch(True)                  # B6
            orig_start = starts[ns]
        else:
            c.branch(False)
            best = olen
            for i in range(olen):
                if orig_to_norm[i] >= ns and orig_to_norm[i] < best:
                    best = orig_to_norm[i]
            orig_start = best
        if (ne - 1) <= nlen and ne - 1 >= 0 and ends[ne - 1] != -1:
            c.branch(True)                  # B7
            orig_end = ends[ne - 1] + 1
        else:
            c.branch(False)
            orig_end = orig_start + (ne - ns)
        if ne < nlen and ne >= 1 and normalized[ne - 1] == " ":
            c.branch(True)                  # B8
            while orig_end < olen and original[orig_end] in WS:
                c.loop()
                orig_end += 1
        else:
            c.branch(False)
        if orig_end > olen:
            orig_end = olen


class _Twin(TwinBase):
    PY_MODULE = "tools/fuzzy_match.py"
    PY_FN = "_map_normalized_positions"
    C_FN = "fuzzy_map_normalized_positions"

    def call(self, inp, inputs, idx=0):
        return ""                           # the harness folds no value

    def trace(self, inp, inputs, idx=0):
        original, _, rest = inputs[idx].partition("|")
        normalized, _, spec = rest.partition("|")
        matches = _parse_spans(spec)
        c = Cup(getattr(self, "_cup_label", self.C_FN))
        _walk(c, original, normalized, matches)
        return c.finalize()


_t = _Twin()
trace = _t.trace
run = _t.run
