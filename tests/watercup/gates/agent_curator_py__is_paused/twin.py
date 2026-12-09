"""twin for agent/curator.py:is_paused (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/curator.py"
    PY_FN = "is_paused"
    C_FN = "cur_is_paused"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.curator")
        state = fx.get("state")
        base = {"paused": False}
        if isinstance(state, dict):
            base.update({k: v for k, v in state.items()})
        old = mod.load_state
        mod.load_state = lambda: base
        try:
            return "true" if self._fn() else "false"
        finally:
            mod.load_state = old

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
