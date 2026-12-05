"""twin for hermes_cli/update_cmd.py:_warn_orphaned_update_autostashes (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_stash.py"
    PY_FN = "_warn_orphaned_update_autostashes"
    C_FN = "_warn_orphaned_update_autostashes"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
