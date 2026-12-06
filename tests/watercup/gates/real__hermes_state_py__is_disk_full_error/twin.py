"""twin for hermes_state.py:is_disk_full_error (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "storage_errors.py"
    PY_FN = "is_disk_full_error"
    C_FN = "hs_is_disk_full_error"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
