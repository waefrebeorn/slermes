'''twin for agent/display.py:_read_file_line_label.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/display.py"
    PY_FN = "_read_file_line_label"
    C_FN = "disp_read_file_label_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.display")
        return mod._read_file_line_label(fx.get("args") or {})

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
