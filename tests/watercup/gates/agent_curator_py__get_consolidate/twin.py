"""twin for agent/curator.py:get_consolidate (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/curator.py"
    PY_FN = "get_consolidate"
    C_FN = "cur_get_consolidate"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.curator")
        cfg = fx.get("config") or {}
        old = mod._load_config
        mod._load_config = lambda: cfg
        try:
            return "true" if self._fn() else "false"
        finally:
            mod._load_config = old

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
