"""twin for agent/transports/base.py:build_kwargs -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transports/base.py"
    PY_FN = "build_kwargs"
    C_FN = "trb_build_kwargs"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
