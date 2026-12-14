"""twin for hermes_cli/tools_config.py:_post_setup_already_installed (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config_post_setup.py"
    PY_FN = "_post_setup_already_installed"
    C_FN = "tools_config_post_setup_already_installed"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
