"""twin for agent/file_safety.py:get_cross_profile_warning -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/file_safety.py"
    PY_FN = "get_cross_profile_warning"
    C_FN = "fsf_get_cross_profile_warning"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
