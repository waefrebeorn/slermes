"""twin for tools/approval.py:_is_verification_artifact_cleanup (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/detection/patterns.py"
    PY_FN = "_is_verification_artifact_cleanup"
    C_FN = "appr_u_is_verification_artifact_cleanup"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
