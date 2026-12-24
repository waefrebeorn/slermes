"""twin for tools/mcp/auth/coordinator.py:_with_discovery_context (thin: shared runtime, cross-OS)."""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "_with_discovery_context"
    C_FN = "ca_with_discovery_context_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        # The helper rebuilds the same exception type with the composed message.
        return str(self._mod._with_discovery_context(Exception(fx["exc"]), fx["failures"]))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run