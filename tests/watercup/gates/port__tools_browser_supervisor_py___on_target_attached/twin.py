"""twin for tools/browser_supervisor.py:_on_target_attached (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "browser/supervisor_frames.py"
    PY_FN = "_on_target_attached"
    C_FN = "browser_supervisor_on_target_attached"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
