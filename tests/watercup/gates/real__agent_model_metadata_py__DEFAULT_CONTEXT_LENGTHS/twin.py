"""twin for the DATA in agent/model_metadata.py:DEFAULT_CONTEXT_LENGTHS.

Data parity, not a function call: a catalogue snapshot drifts silently because a stale table
still answers consistently, so no behavioural fixture can catch it.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "DEFAULT_CONTEXT_LENGTHS"
    C_FN = "gaps_dcl_dump"

    def call(self, inp, inputs, idx=0):
        d = self._mod.DEFAULT_CONTEXT_LENGTHS
        return ";".join(f"{k}={int(v)}" for k, v in sorted(d.items())) or "EMPTY"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
