"""twin for hermes_cli/setup.py:_read_nearest_vercel_project (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/setup_terminal.py"
    PY_FN = "_read_nearest_vercel_project"
    C_FN = "_read_nearest_vercel_project"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
