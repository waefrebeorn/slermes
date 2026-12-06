"""twin for hermes_state.py:_database_has_content (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "sqlite_support.py"
    PY_FN = "_database_has_content"
    C_FN = "_database_has_content"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
