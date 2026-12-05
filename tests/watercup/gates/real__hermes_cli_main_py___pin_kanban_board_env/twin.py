"""twin for hermes_cli/main.py:_pin_kanban_board_env (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_tui_launch.py"
    PY_FN = "_pin_kanban_board_env"
    C_FN = "main_u_pin_kanban_board_env"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
