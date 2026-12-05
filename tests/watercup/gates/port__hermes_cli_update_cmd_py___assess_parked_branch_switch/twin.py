"""twin for hermes_cli/update_cmd.py:_assess_parked_branch_switch (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_git.py"
    PY_FN = "_assess_parked_branch_switch"
    C_FN = "_assess_parked_branch_switch"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
