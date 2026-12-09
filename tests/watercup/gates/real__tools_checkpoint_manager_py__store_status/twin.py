"""twin for tools/checkpoint_manager.py:store_status (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/checkpoints/maintenance.py"
    PY_FN = "store_status"
    C_FN = "store_status"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
