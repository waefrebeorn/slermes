'''twin for hermes_cli/status.py:_estop_status_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/status.py"
    PY_FN = "_estop_status_line"
    C_FN = "st37_estop_status_line_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import agent.estop as _estop
        mod = _sys.modules.get("hermes_cli.status")
        _orig = getattr(_estop, "get_state", None)
        if _orig is not None:
            _estop.get_state = lambda: fx.get("state")
        try:
            r = mod._estop_status_line()
            return "null" if r is None else r
        finally:
            if _orig is not None:
                _estop.get_state = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
