"""twin for agent/credential_pool.py:_normalize_pool_auth_type (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_normalize_pool_auth_type"
    C_FN = "agent_credential_pool_u_normalize_pool_auth_type"

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(inp)
        return self._fn(fx.get("provider"), fx.get("token"), fx.get("auth_type"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
