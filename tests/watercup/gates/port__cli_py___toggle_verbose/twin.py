"""twin for cli.py:_toggle_verbose (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_info_mixin.py"
    PY_FN = "_toggle_verbose"
    C_FN = "_toggle_verbose"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
