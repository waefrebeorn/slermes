"""twin for agent/credential_pool.py:CredentialPool.has_credentials."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "CredentialPool.has_credentials"
    C_FN = "cpl_has_credentials_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import threading as _th
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credential_pool")
        pool = mod.CredentialPool.__new__(mod.CredentialPool)
        pool._lock = _th.RLock()
        pool._entries = list(fx.get("entries") or [])
        return "true" if pool.has_credentials() else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
