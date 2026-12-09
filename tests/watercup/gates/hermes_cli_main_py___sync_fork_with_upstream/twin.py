"""twin for hermes_cli/main.py:_sync_fork_with_upstream (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_git.py"
    PY_FN = "_sync_fork_with_upstream"
    C_FN = "main_u_sync_fork_with_upstream"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
