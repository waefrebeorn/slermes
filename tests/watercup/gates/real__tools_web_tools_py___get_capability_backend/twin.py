"""twin for tools/web_tools.py:_get_capability_backend -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/web_tools.py"
    PY_FN = "_get_capability_backend"
    C_FN = "web_get_capability_backend"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
