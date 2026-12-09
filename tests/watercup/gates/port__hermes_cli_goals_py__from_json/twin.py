'''twin for hermes_cli/goals.py:GoalState.from_json.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "GoalState.from_json"
    C_FN = "gl27_from_json_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.goals")
        try:
            return mod.GoalState.from_json(bytes.fromhex(fx["raw_hex"]).decode("utf-8") if "raw_hex" in fx else (fx.get("raw") or "")).to_json()
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
