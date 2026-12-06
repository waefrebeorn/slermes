"""twin for gateway/run.py:_model_catalog_refresh_watcher (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_watchers.py"
    PY_FN = "_model_catalog_refresh_watcher"
    C_FN = "_model_catalog_refresh_watcher"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
