'''twin for hermes_cli/goals.py:GoalState.render_subgoals_block.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "GoalState.render_subgoals_block"
    C_FN = "gl_render_subgoals_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.goals")
        st = mod.GoalState.__new__(mod.GoalState)
        st.subgoals = list(fx.get("subgoals") or [])
        return st.render_subgoals_block()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
