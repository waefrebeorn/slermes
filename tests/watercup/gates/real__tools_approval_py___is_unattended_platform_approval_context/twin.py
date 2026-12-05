"""twin for tools/approval.py:_is_unattended_platform_approval_context (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_context.py"
    PY_FN = "_is_unattended_platform_approval_context"
    C_FN = "_is_unattended_platform_approval_context"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
