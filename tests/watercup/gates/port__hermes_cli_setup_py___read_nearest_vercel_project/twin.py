"""twin for hermes_cli/setup_terminal.py:_read_nearest_vercel_project -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/setup_terminal.py"
    PY_FN = "_read_nearest_vercel_project"
    C_FN = "read_nearest_vercel_project"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
