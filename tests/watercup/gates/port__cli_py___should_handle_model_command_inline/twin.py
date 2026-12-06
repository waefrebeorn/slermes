"""twin for cli.py:_should_handle_model_command_inline (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_model_switch_mixin.py"
    PY_FN = "_should_handle_model_command_inline"
    C_FN = "_should_handle_model_command_inline"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
