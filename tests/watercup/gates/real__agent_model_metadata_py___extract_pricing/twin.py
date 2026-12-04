"""twin for agent/model_metadata.py:_extract_pricing (1 dict arg)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_extract_pricing"
    C_FN = "provider_extract_pricing"

    def call(self, inp, inputs, idx=0):
        payload = json.loads(inp) if isinstance(inp, str) else inp
        if not isinstance(payload, dict):
            return "{}"
        return json.dumps(self._mod._extract_pricing(payload), separators=(",", ":"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
