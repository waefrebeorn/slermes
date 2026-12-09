"""twin for agent/credential_pool.py:_next_priority."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_next_priority"
    C_FN = "cpl_next_priority_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credential_pool")
        entries = []
        for e in fx.get("entries") or []:
            ent = mod.PooledCredential.__new__(mod.PooledCredential)
            ent.priority = e.get("priority")
            entries.append(ent)
        return str(mod._next_priority(entries))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
