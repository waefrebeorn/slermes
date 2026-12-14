"""twin for tools/skill_manager_tool.py:_org_mirror_write_guard -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skill_manager_tool.py"
    PY_FN = "_org_mirror_write_guard"
    C_FN = "skillmgr_org_mirror_write_guard"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
