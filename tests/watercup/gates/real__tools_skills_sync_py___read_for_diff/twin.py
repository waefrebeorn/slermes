"""twin for tools/skills_sync.py:_read_for_diff (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skills_sync_bundled_ops.py"
    PY_FN = "_read_for_diff"
    C_FN = "_read_for_diff"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
