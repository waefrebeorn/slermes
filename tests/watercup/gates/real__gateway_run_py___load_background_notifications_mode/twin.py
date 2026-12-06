"""twin for gateway/run.py:_load_background_notifications_mode (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_config_loaders.py"
    PY_FN = "_load_background_notifications_mode"
    C_FN = "_load_background_notifications_mode"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
