"""twin for tools/mcp/auth/coordinator.py:google_offline_access_params (thin: shared runtime, cross-OS)."""
import json as _json
from types import SimpleNamespace

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "google_offline_access_params"
    C_FN = "ca_google_offline_access_params_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        issuer = fx.get("issuer")
        ctx = SimpleNamespace(oauth_metadata=None if issuer is None else SimpleNamespace(issuer=issuer))
        return self._mod.google_offline_access_params(ctx)

    def norm(self, c, result):
        c.valstr(_json.dumps(result, sort_keys=True, separators=(",", ":")))


_t = _Twin()
trace = _t.trace
run = _t.run