"""twin for tools/mcp/auth/coordinator.py:_metadata_issuer (thin: shared runtime, cross-OS)."""
import json as _json
from types import SimpleNamespace

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "_metadata_issuer"
    C_FN = "ca_metadata_issuer_json"
    NORM_NONE = True  # the C side renders Python None as "NULL", not ""

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        meta = fx.get("oauth_metadata")
        ctx = SimpleNamespace(
            oauth_metadata=None if meta is None else SimpleNamespace(issuer=meta.get("issuer"))
        )
        return self._mod._metadata_issuer(ctx)

    def norm(self, c, result):
        c.valstr("NULL" if result is None else result)


_t = _Twin()
trace = _t.trace
run = _t.run