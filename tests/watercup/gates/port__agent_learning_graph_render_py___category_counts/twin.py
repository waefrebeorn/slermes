'''twin for agent/learning_graph_render.py:_category_counts.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph_render.py"
    PY_FN = "_category_counts"
    C_FN = "lg_category_counts_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.learning_graph_render")
        return ";".join("%s=%d" % kv for kv in mod._category_counts(fx.get("payload") or {}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
