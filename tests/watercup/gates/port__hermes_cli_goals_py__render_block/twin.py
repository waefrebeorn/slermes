'''twin for hermes_cli/goals.py:GoalContract.render_block.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "GoalContract.render_block"
    C_FN = "gl27_contract_render_block_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.goals")
        return mod.GoalContract.from_dict(fx.get("contract")).render_block()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
