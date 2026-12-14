"""twin for tools/skills_sync.py:_index_active_skills -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skills_sync.py"
    PY_FN = "_index_active_skills"
    C_FN = "skillsync_index_active_skills"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
