"""twin for cli.py:_termux_example_image_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_terminal_input.py"
    PY_FN = "_termux_example_image_path"
    C_FN = "_termux_example_image_path"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
