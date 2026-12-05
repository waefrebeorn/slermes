"""twin for tools/approval.py:_present_with_selected_transport (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_prompt.py"
    PY_FN = "_present_with_selected_transport"
    C_FN = "_present_with_selected_transport"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
