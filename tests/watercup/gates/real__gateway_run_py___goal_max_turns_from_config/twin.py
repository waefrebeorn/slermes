"""twin for gateway/run.py:_goal_max_turns_from_config (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_goals.py"
    PY_FN = "_goal_max_turns_from_config"
    C_FN = "_goal_max_turns_from_config"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
