"""twin for agent/model_metadata.py:_longest_key_match.

The table is passed as an ORDERED list of pairs so the twin builds the same dict in the same
insertion order -- Python's sorted(..., reverse=True) is stable, so on equal lengths the answer is
whatever came first in the table.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_longest_key_match"
    C_FN = "mm_longest_key_match"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        table = {k: v for k, v in spec.get("table") or []}
        hit = self._mod._longest_key_match(table, spec.get("model", ""))
        if hit is None:
            return "NONE"
        return f"{hit[0]}={json.dumps(hit[1], separators=(',', ':'))}"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
