'''twin for agent/context_breakdown.py:_split_tools.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_breakdown.py"
    PY_FN = "_split_tools"
    C_FN = "cb_split_tools_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_breakdown")
        def _nm(t):
            fn = t.get("function") if isinstance(t, dict) else None
            return str((fn if isinstance(fn, dict) else t).get("name") or "")
        _b, _m, _s = mod._split_tools(fx.get("tools") or [])
        return "builtin:%s|mcp:%s|subagent:%s" % (",".join(_nm(t) for t in _b), ",".join(_nm(t) for t in _m), ",".join(_nm(t) for t in _s))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
