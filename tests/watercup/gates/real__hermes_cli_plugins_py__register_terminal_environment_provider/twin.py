"""twin for hermes_cli/plugins.py:register_terminal_environment_provider (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_context.py"
    PY_FN = "register_terminal_environment_provider"
    C_FN = "register_terminal_environment_provider"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
