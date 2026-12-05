"""twin for tools/approval.py:_match_user_deny_rule (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_floors.py"
    PY_FN = "_match_user_deny_rule"
    C_FN = "appr_u_match_user_deny_rule"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
