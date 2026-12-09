"""twin for agent/credential_pool.py:credential_pool_matches_provider
(non-custom + empty-URL arms; config-backed custom arms unmeasured)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "credential_pool_matches_provider"
    C_FN = "cp_pool_matches_provider"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credential_pool")
        if fx.get("pool_is_str"):
            pool = fx.get("pool")
        elif fx.get("pool") is None:
            pool = object()  # adapter without provider attr
        else:
            pool = _sys.modules["types"].SimpleNamespace(provider=fx.get("pool"))
        r = mod.credential_pool_matches_provider(
            pool, fx.get("provider"), base_url=fx.get("base_url"))
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
