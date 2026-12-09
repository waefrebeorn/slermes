'''twin for hermes_cli/goals.py:_pid_alive.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "_pid_alive"
    C_FN = "gl27_pid_alive_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        import gateway.status as _gs
        mod = _sys.modules.get("hermes_cli.goals")
        _orig = getattr(_gs, "_pid_exists", None)
        if _orig is not None:
            _gs._pid_exists = lambda pid: bool(fx.get("exists"))
        try:
            return "true" if mod._pid_alive(fx.get("pid") or 0) else "false"
        finally:
            if _orig is not None:
                _gs._pid_exists = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
