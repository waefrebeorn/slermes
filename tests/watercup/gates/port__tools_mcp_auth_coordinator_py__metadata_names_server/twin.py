"""twin for tools/mcp/auth/coordinator.py:_metadata_names_server (thin: shared runtime, cross-OS)."""
import json as _json
from types import SimpleNamespace

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "_metadata_names_server"
    C_FN = "ca_metadata_names_server_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        return self._mod._metadata_names_server(
            SimpleNamespace(issuer=fx["issuer"]), fx["advertised"])

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run