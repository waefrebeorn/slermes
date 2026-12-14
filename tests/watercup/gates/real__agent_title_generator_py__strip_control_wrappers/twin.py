"""twin for agent/title_generator.py:strip_control_wrappers -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/title_generator.py"
    PY_FN = "strip_control_wrappers"
    C_FN = "title_strip_control_wrappers"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
