'''twin for hermes_cli/goals.py:GoalState.to_json.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "GoalState.to_json"
    C_FN = "gl27_to_json_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.goals")
        _st = mod.GoalState.from_json(_json.dumps(fx.get("state")))
        return _st.to_json()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
