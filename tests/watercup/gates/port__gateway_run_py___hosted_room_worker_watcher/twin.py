"""twin for gateway/run.py:_hosted_room_worker_watcher (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_startup.py"
    PY_FN = "_hosted_room_worker_watcher"
    C_FN = "_hosted_room_worker_watcher"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
