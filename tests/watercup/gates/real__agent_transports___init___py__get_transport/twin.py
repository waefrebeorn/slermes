"""twin for agent/transports/__init__.py:get_transport -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transports/__init__.py"
    PY_FN = "get_transport"
    C_FN = "tri_get_transport"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
