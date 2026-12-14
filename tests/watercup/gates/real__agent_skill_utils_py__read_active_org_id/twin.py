"""twin for agent/skill_utils.py:read_active_org_id -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/skill_utils.py"
    PY_FN = "read_active_org_id"
    C_FN = "skillu_read_active_org_id"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
