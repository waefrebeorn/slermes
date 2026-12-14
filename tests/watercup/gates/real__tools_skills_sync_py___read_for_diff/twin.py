"""twin for tools/skills_sync_bundled_ops.py:_read_for_diff -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skills_sync_bundled_ops.py"
    PY_FN = "_read_for_diff"
    C_FN = "sys_read_for_diff"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
