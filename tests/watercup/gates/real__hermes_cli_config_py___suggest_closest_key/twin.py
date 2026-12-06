"""twin for hermes_cli/config.py:_suggest_closest_key.

Fixtures are "KEY|cand1,cand2,..."; pack the suggestion or "none".
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_suggest_closest_key"
    C_FN = "config_py_suggest_closest_key"

    def call(self, inp, inputs, idx=0):
        key, _, rest = inp.partition("|")
        cands = set(rest.split(",")) if rest else set()
        result = self._mod._suggest_closest_key(key, cands)
        return result if result is not None else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
