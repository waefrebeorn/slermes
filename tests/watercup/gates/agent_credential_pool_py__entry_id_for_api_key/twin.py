"""twin for agent/credential_pool.py:CredentialPool.entry_id_for_api_key."""
from watercup_twin_runtime import TwinBase


def _entry(mod, id_, key):
    e = mod.PooledCredential.__new__(mod.PooledCredential)
    e.id = id_
    e.provider = "openai"
    e.access_token = key
    return e


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "CredentialPool.entry_id_for_api_key"
    C_FN = "cp_entry_id_for_api_key"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import threading as _th
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credential_pool")
        pool = mod.CredentialPool.__new__(mod.CredentialPool)
        pool._lock = _th.RLock()
        pool._entries = [_entry(mod, e.get("id"), e.get("runtime_api_key"))
                         for e in fx.get("entries") or []]
        pool._current_id = fx.get("current_id")
        if fx.get("hint_present"):
            r = pool.entry_id_for_api_key(fx.get("hint"))
        else:
            r = pool.entry_id_for_api_key()
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
