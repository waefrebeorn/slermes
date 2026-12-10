'''twin for tools/delegation_live_log.py:_one_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/live_log.py"
    PY_FN = "_one_line"
    C_FN = "dll41_one_line_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.subagents.live_log")
        return mod._one_line(fx.get("text"), fx.get("limit") or 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
