"""twin for cli.py:_recover_terminal_input_modes (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_terminal_mixin.py"
    PY_FN = "_recover_terminal_input_modes"
    C_FN = "_recover_terminal_input_modes"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
