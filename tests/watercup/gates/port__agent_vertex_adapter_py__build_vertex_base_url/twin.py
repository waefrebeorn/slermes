'''twin for agent/vertex_adapter.py:build_vertex_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/vertex_adapter.py"
    PY_FN = "build_vertex_base_url"
    C_FN = "vx_build_base_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.vertex_adapter")
        if fx.get("region") is not None:
            return mod.build_vertex_base_url(fx.get("project_id") or "", fx.get("region"))
        return mod.build_vertex_base_url(fx.get("project_id") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
