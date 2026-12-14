"""twin for agent/image_routing.py:_coerce_mode -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/image_routing.py"
    PY_FN = "_coerce_mode"
    C_FN = "imgr_coerce_mode"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
