"""twin for cli.py:_maybe_continue_goal_after_turn (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_loops_mixin.py"
    PY_FN = "_maybe_continue_goal_after_turn"
    C_FN = "_maybe_continue_goal_after_turn"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
