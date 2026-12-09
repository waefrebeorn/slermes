'''twin for agent/verification_stop.py:_format_changed_paths.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/verification_stop.py"
    PY_FN = "_format_changed_paths"
    C_FN = "vs_format_changed_paths_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.verification_stop")
        return mod._format_changed_paths(fx.get("paths") or [])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
