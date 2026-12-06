"""twin for hermes_cli/config.py:_deep_merge.

Fixtures are "BASE_JSON|OVERRIDE_JSON"; pack is the compact JSON dump
(python-default separators ", " / ": ", matching libjson dumps) of the merged dict -- insertion order follows
base.copy() then override items, matching the C libjson dump order.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_deep_merge"
    C_FN = "config_py_deep_merge"

    def call(self, inp, inputs, idx=0):
        base_s, over_s = inp.split("|", 1)
        result = self._mod._deep_merge(json.loads(base_s), json.loads(over_s))
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
