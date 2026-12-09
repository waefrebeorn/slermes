"""twin for agent/credential_pool.py:CredentialPool._current_unlocked."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "CredentialPool._current_unlocked"
    C_FN = "cpl_current_unlocked_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credential_pool")
        pool = mod.CredentialPool.__new__(mod.CredentialPool)
        pool._current_id = fx.get("current_id")
        pool._entries = []
        for e in fx.get("entries") or []:
            ent = mod.PooledCredential.__new__(mod.PooledCredential)
            ent.id = e.get("id")
            pool._entries.append(ent)
        r = pool._current_unlocked()
        return r.id if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
