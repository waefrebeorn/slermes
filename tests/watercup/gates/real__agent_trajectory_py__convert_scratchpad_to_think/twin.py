"""twin for agent/trajectory.py:convert_scratchpad_to_think -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/trajectory.py"
    PY_FN = "convert_scratchpad_to_think"
    C_FN = "trj_convert_scratchpad_to_think"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
