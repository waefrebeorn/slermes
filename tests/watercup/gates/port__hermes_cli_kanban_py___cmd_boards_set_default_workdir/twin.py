"""twin for hermes_cli/kanban.py:_cmd_boards_set_default_workdir (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_boards.py"
    PY_FN = "_cmd_boards_set_default_workdir"
    C_FN = "_cmd_boards_set_default_workdir"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
