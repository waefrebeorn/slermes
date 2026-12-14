"""twin for agent/title_generator.py:derive_title -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/title_generator.py"
    PY_FN = "derive_title"
    C_FN = "title_derive_title"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
