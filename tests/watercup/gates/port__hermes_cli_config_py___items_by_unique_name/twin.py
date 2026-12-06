"""twin for hermes_cli/config.py:_items_by_unique_name.

Fixtures are JSON values; pack dump(indexed) or "none".
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_items_by_unique_name"
    C_FN = "config_py_items_by_unique_name"

    def call(self, inp, inputs, idx=0):
        result = self._fn(json.loads(inp))
        return "none" if result is None else json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
