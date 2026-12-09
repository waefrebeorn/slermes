'''twin for agent/verification_stop.py:_is_non_code_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/verification_stop.py"
    PY_FN = "_is_non_code_path"
    C_FN = "vs_is_non_code_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.verification_stop")
        return "true" if mod._is_non_code_path(fx.get("raw") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
