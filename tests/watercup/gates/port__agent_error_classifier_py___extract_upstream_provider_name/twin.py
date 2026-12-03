"""twin for agent/error_classifier.py:_extract_upstream_provider_name."""
import json as _json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/error_classifier.py"
    PY_FN = "_extract_upstream_provider_name"
    C_FN = "_extract_upstream_provider_name"
    # None is a real answer here (no provider name), and the runtime otherwise renders it as ""
    # without consulting norm(); the harness cups "<null>" for NULL.
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        return self._fn((_json.loads(inp).get("body") or {}))

    def norm(self, c, result):
        c.valstr("<null>" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
