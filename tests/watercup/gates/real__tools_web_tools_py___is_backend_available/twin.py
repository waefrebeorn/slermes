"""twin for tools/web_tools.py:_is_backend_available -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/web_tools.py"
    PY_FN = "_is_backend_available"
    C_FN = "web_is_backend_available"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
