"""twin for hermes_cli/update_cmd.py:_stop_process_trees (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/old_updater_deps.py"
    PY_FN = "_stop_process_trees"
    C_FN = "update_stop_process_trees"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
