"""twin: hermes_cli.gateway._systemctl_cmd, LIVE.

The falsy branch calls _ensure_user_systemd_env() -> os.getuid(), which Windows lacks, so without the
shim the reference raises and only the truthy branch is reachable. posix_shim installs getuid/geteuid
returning 1000 -- the value is not part of this function's contract beyond "not root"; what it buys is
that the USER branch becomes reachable, which is the branch the C port had wrong.
"""
from posix_shim import install_posix_shim
install_posix_shim()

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
