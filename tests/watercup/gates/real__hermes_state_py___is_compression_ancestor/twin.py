"""twin for hermes_state.py:_is_compression_ancestor (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/titles.py"
    PY_FN = "_is_compression_ancestor"
    C_FN = "is_compression_ancestor"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
