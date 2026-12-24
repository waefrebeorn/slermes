"""twin for tools/mcp/auth/coordinator.py:redirect_iss_for_issuer (thin: shared runtime, cross-OS)."""
import json as _json
from types import SimpleNamespace

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "redirect_iss_for_issuer"
    C_FN = "ca_redirect_iss_for_issuer_json"
    NORM_NONE = True  # the C side renders Python None as "NULL", not ""

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        ctx = SimpleNamespace(
            oauth_metadata=SimpleNamespace(issuer=fx["issuer"]),
            auth_server_url=fx["auth_server_url"],
        )
        return self._mod.redirect_iss_for_issuer(ctx, fx.get("iss"))

    def norm(self, c, result):
        c.valstr("NULL" if result is None else result)


_t = _Twin()
trace = _t.trace
run = _t.run