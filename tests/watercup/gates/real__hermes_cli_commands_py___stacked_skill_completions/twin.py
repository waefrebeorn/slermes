"""twin for hermes_cli/commands.py:_stacked_skill_completions (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/commands_completion.py"
    PY_FN = "_stacked_skill_completions"
    C_FN = "_stacked_skill_completions"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
