"""twin for agent/relay_tools.py:_jsonable -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/relay_tools.py"
    PY_FN = "_jsonable"
    C_FN = "relay_tools_jsonable"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
