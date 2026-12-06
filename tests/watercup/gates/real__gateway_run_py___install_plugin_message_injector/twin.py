"""twin for gateway/run.py:_install_plugin_message_injector (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_plugin_injection.py"
    PY_FN = "_install_plugin_message_injector"
    C_FN = "_install_plugin_message_injector"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
