"""twin for tools/mcp/auth/coordinator.py:HermesMCPOAuthProvider._hermes_live_ttl (thin: shared runtime, cross-OS)."""
import json as _json
from types import SimpleNamespace

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "HermesMCPOAuthProvider._hermes_live_ttl"
    C_FN = "ca_live_ttl_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        # The token object always exists; expires_in None means "no expiry issued"
        # (live), which is distinct from a missing token object (not live).
        tokens = SimpleNamespace(expires_in=fx.get("expires_in"))
        holder = SimpleNamespace(context=SimpleNamespace(current_tokens=tokens))
        fn = getattr(self._mod.HermesMCPOAuthProvider, "_hermes_live_ttl")
        return fn(holder)

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run