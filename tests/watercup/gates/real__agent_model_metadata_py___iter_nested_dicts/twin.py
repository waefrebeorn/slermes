"""twin for agent/model_metadata.py:_iter_nested_dicts (a generator: materialise it)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_iter_nested_dicts"
    C_FN = "mmd_iter_nested_dicts"

    def call(self, inp, inputs, idx=0):
        payload = json.loads(inp) if isinstance(inp, str) else inp
        return list(self._mod._iter_nested_dicts(payload))

    def norm(self, c, result):
        c.valstr(json.dumps(result, separators=(",", ":")))


_t = _Twin()
trace = _t.trace
run = _t.run
