"""twin: hermes_cli.gateway._systemctl_cmd, LIVE.

Measured on this host: the FALSY branch is not measurable at all. python does
`if not system: _ensure_user_systemd_env()`, and that helper calls os.getuid(), which Windows does not
have -- so the reference raises AttributeError for system=False/""/0. Only the truthy branch runs, and it
returns one constant list, so no fixture set can discriminate. The runner reports this as
NON-DISCRIMINATING, which is the honest verdict: the C truthiness fix is correct but unprovable here.
"""
import json as _j
import hermes_cli.gateway as _mod
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_systemctl_cmd"
    C_FN = "cgw_u_systemctl_cmd"
    def call(self, inp, inputs, idx=0):
        try:
            val = _j.loads(inp)
        except Exception:
            val = inp
        return self._fn(val)
    def norm(self, c, result):
        c.valstr(_j.dumps(list(result), separators=(",", ":")))
_t=_Twin(); trace=_t.trace; run=_t.run
