"""twin for agent/pet/store.py:_safe_slug -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/pet/store.py"
    PY_FN = "_safe_slug"
    C_FN = "pet_safe_slug"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
