"""twin for agent/learning_graph_render.py:_ChartBucket.total."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph_render.py"
    PY_FN = "total"
    C_FN = "learning_graph_render_bucket_total"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.learning_graph_render")
        b = mod._ChartBucket("x", 0.0)
        b.nodes = fx.get("nodes") or []
        return str(b.total)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
