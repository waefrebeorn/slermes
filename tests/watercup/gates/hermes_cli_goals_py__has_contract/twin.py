'''twin for hermes_cli/goals.py:GoalManager.has_contract.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "GoalManager.has_contract"
    C_FN = "gl_has_contract_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.goals")
        import types as _types
        mgr = mod.GoalManager.__new__(mod.GoalManager)
        if fx.get("has_state"):
            st = mod.GoalState.__new__(mod.GoalState)
            st.contract = mod.GoalContract.from_dict(fx.get("contract")) if fx.get("contract") is not None else None
            mgr._state = st
        else:
            mgr._state = None
        return "true" if mgr.has_contract() else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
