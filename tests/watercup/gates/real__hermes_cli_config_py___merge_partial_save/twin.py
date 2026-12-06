"""twin for hermes_cli/config.py:_merge_partial_save.

Fixtures are "RAW_JSON|OVERRIDE_JSON"; pack is json.dumps (default
separators, matching libjson dumps) preserving LIVE insertion order.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_merge_partial_save"
    C_FN = "config_py_merge_partial_save"

    def call(self, inp, inputs, idx=0):
        raw_s, over_s = inp.split("|", 1)
        result = self._mod._merge_partial_save(json.loads(raw_s), json.loads(over_s))
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
