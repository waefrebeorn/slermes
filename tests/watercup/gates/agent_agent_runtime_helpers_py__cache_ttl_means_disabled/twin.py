"""twin for agent/agent_runtime_helpers.py:cache_ttl_means_disabled.

The fixture tags the Python value's shape (str / none / false / true / int) so both sides receive the same
semantic input: the predicate's whole subject is `ttl is False`, `ttl is None` and str(ttl).lower().
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "cache_ttl_means_disabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        kind = fx.get("kind", "str")
        val = fx.get("value")
        if kind == "none":
            return self._fn(None)
        if kind == "false":
            return self._fn(False)
        if kind == "true":
            return self._fn(True)
        if kind == "int":
            return self._fn(300)
        return self._fn(val)

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run
