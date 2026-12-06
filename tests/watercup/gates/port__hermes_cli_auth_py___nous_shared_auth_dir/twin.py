"""twin for hermes_cli/auth.py:_nous_shared_auth_dir (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_nous.py"
    PY_FN = "_nous_shared_auth_dir"
    C_FN = "auth_nous_shared_auth_dir"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
