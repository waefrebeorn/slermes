"""twin for hermes_cli/update_cmd.py:_park_stashed_changes (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_stash.py"
    PY_FN = "_park_stashed_changes"
    C_FN = "_park_stashed_changes"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
