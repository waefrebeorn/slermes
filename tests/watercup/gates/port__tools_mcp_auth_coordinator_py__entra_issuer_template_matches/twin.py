"""twin for tools/mcp/auth/coordinator.py:entra_issuer_template_matches (thin: shared runtime, cross-OS)."""
import json as _json
from types import SimpleNamespace

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "entra_issuer_template_matches"
    C_FN = "ca_entra_issuer_template_matches_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        return self._mod.entra_issuer_template_matches(
            SimpleNamespace(issuer=fx["issuer"]), fx.get("auth_server_url"))

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run