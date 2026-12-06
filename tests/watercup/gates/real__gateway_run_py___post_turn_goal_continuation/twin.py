"""twin for gateway/run.py:_post_turn_goal_continuation (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_goals.py"
    PY_FN = "_post_turn_goal_continuation"
    C_FN = "grun_u_post_turn_goal_continuation"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
