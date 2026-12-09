'''twin for agent/learning_graph_render.py:_date_at.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph_render.py"
    PY_FN = "_date_at"
    C_FN = "lg_date_at_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.learning_graph_render")
        r = mod._date_at(fx.get("rec") or {}, fx.get("reveal") or 0.0)
        return "null" if r is None else repr(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
