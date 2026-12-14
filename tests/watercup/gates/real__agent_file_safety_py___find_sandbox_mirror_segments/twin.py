"""twin for agent/file_safety.py:_find_sandbox_mirror_segments -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/file_safety.py"
    PY_FN = "_find_sandbox_mirror_segments"
    C_FN = "fsf_find_sandbox_mirror_segments"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
