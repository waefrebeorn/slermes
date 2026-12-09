'''twin for agent/learning_graph_render.py:_node_score.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph_render.py"
    PY_FN = "_node_score"
    C_FN = "lg_node_score_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.learning_graph_render")
        return repr(mod._node_score(fx.get("node") or {}, fx.get("rec") or 0.0))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
