"""twin for tools/skills_sync.py:restore_official_optional_skill (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skills_sync_optional.py"
    PY_FN = "restore_official_optional_skill"
    C_FN = "restore_official_optional_skill"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
