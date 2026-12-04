"""twin for agent/error_classifier.py:_is_openrouter_upstream_error."""
import json as _json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/error_classifier.py"
    PY_FN = "_is_openrouter_upstream_error"
    C_FN = "_is_openrouter_upstream_error"

    def call(self, inp, inputs, idx=0):
        o = _json.loads(inp)
        return self._fn(o.get("body") or {}, o.get("provider") or "")

    def norm(self, c, result):
        c.valstr("True" if result else "False")


_t = _Twin()
trace = _t.trace
run = _t.run
