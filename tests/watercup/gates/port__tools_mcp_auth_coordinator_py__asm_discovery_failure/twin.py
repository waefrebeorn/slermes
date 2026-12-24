"""twin for tools/mcp/auth/coordinator.py:_asm_discovery_failure (thin: shared runtime, cross-OS)."""
import json as _json
from types import SimpleNamespace

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "_asm_discovery_failure"
    C_FN = "ca_asm_discovery_failure_json"
    NORM_NONE = True  # the C side renders Python None as "NULL", not ""

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        req = SimpleNamespace(url=fx["url"]) if fx.get("has_request") else None
        resp = SimpleNamespace(request=req, status_code=fx.get("status"))
        return self._mod._asm_discovery_failure(resp)

    def norm(self, c, result):
        c.valstr("NULL" if result is None else result)


_t = _Twin()
trace = _t.trace
run = _t.run