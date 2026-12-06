"""twin for tools/browser_supervisor.py:_on_dialog_opening (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "browser/supervisor_dialogs.py"
    PY_FN = "_on_dialog_opening"
    C_FN = "browser_supervisor_on_dialog_opening"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
