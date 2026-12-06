"""twin for gateway/run.py:_schedule_slow_reconnect_watcher_respawn (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_adapters.py"
    PY_FN = "_schedule_slow_reconnect_watcher_respawn"
    C_FN = "_schedule_slow_reconnect_watcher_respawn"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
