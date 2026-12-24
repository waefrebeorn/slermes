"""twin for tools/mcp/auth/coordinator.py:metadata_issued_by_origin (thin: shared runtime, cross-OS)."""
import json as _json
from types import SimpleNamespace

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "metadata_issued_by_origin"
    C_FN = "ca_metadata_issued_by_origin_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        return self._mod.metadata_issued_by_origin(
            SimpleNamespace(issuer=fx["issuer"]),
            fx["auth_server_url"],
            SimpleNamespace(status_code=fx["status"], url=fx["response_url"]),
        )

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run