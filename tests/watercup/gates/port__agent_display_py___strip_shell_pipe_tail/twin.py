'''twin for agent/display.py:_strip_shell_pipe_tail.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/display.py"
    PY_FN = "_strip_shell_pipe_tail"
    C_FN = "disp_strip_pipe_tail_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.display")
        return mod._strip_shell_pipe_tail(fx.get("segment") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
