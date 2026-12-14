"""twin for hermes_cli/config.py:_greedy_literal_match.

The reference returns (literal_key, n) or None; the port returns TEXT ("[\"key\", n]" or "null").
This twin renders the reference result to that same text inside call(), because TwinBase folds a None
return as an empty string -- which made every "no match" fixture disagree with a C side that emits "null".
"""
import json as _j

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_greedy_literal_match"
    C_FN = "greedy_literal_match"

    def call(self, inp, inputs, idx=0):
        fx = inp if isinstance(inp, dict) else _j.loads(inp)
        result = self._fn(fx.get("container"), fx.get("parts"))
        return _j.dumps(list(result) if result else None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else _j.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run
