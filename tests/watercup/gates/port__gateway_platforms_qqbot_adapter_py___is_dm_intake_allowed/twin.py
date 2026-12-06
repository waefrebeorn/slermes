"""twin for gateway/platforms/qqbot/adapter.py:_is_dm_intake_allowed (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/access_policy_mixin.py"
    PY_FN = "_is_dm_intake_allowed"
    C_FN = "qqbot_u_is_dm_intake_allowed"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
