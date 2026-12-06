"""twin for gateway/platforms/signal.py:check_signal_requirements (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/signal/adapter.py"
    PY_FN = "check_signal_requirements"
    C_FN = "sig_check_requirements"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
